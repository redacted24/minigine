<!-- SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved. -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# Tensor Bindings -- Read and Write Simulation Data

> **Deprecated since ovphysx 0.6.** The tensor-binding API this tutorial teaches is superseded
> by the session read/write API — `ovphysx_read` / `ovphysx_write` in C, `PhysX.read` /
> `PhysX.write` in Python. Bindings keep working through the deprecation window but are not the
> recommended path for new code. The runnable session samples are
> `tests/c_samples/output_read_c/` and `tests/python_samples/output_read.py` for reads,
> `tests/python_samples/session_write.py` for a Python write, and
> `tests/c_samples/vehicle_read_write_cpp/` for a C++ session write. Refer to
> [Migrating off Tensor Bindings](../tensor_binding_migration.md).
>
> The `tests/...` paths above are relative to `ovphysx/` in a source checkout.
> In the **Python wheel**, the two Python files are
> `samples/python_samples/output_read.py` and
> `samples/python_samples/session_write.py`, relative to the directory containing
> `ovphysx.__file__`. The **C/C++ SDK** provides
> `<sdk-root>/samples/c_samples/output_read_c/` and
> `<sdk-root>/samples/c_samples/vehicle_read_write_cpp/`.
> Obtain and configure the separate SDK as described in [SDK Quickstart](quickstart.md).

This tutorial shows how to read and write simulation data through tensor bindings after you attach an ovstage-populated scene. You learn how to use path patterns to bind multiple physics objects in one call, including runtime-only clone paths. The pattern matching rules are specified in [Path patterns](../read_write/path_patterns.md).

## Migrating to the session read/write API

A dedicated guide maps each tensor-binding capability to its session read/write equivalent and
states the cross-cutting differences (packed columns split per attribute, per-axis angular units,
prim-selection subsets, task receipts) once: refer to
[Migrating off Tensor Bindings](../tensor_binding_migration.md).

## Prerequisites

- Complete the [Hello World](hello_world.md) tutorial.
- A USD scene that contains physics-enabled prims matching your binding pattern.
  This tutorial uses `links_chain_sample.usda`, which ships with every package under
  `ovphysx/samples/data/` in the wheel, `<sdk-root>/samples/data/` in the C/C++ SDK,
  and `tests/data/` in a repository checkout.

For the physics concepts behind the quantities these tensors expose — rigid
bodies, articulations, joints and drives, deformables — and how to author them in
USD, refer to the Simulation Setup pages, starting with
[Rigid Bodies](../simulation_setup/rigid_bodies.md) and
[Articulations](../simulation_setup/articulations.md).

## Code Language

### Python

This complete sample attaches `links_chain_sample.usda`, creates a DOF
velocity-target binding, a link-pose binding, and an optional rigid-body pose
binding from path patterns, writes velocity targets, steps, and reads link
poses back:

```python
# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

# NOTE: this sample demonstrates the deprecated tensor-binding API. New code should use the
# session read/write API (PhysX.read / PhysX.write).

# @implements REQ-PYTHON-SAMPLE-001
# @covers AC-1 AC-2 AC-3

# NOTE: This file is included verbatim in documentation via literalinclude.

#!/usr/bin/env python3
"""
Tensor bindings sample demonstrating simulation data exchange.

.. deprecated:: 0.6.0
    The tensor-binding API shown here is deprecated in favor of the session read/write
    API (``PhysX.read`` / ``PhysX.write``). This sample is retained as the deprecated-API
    example and is removed with the API.

This sample demonstrates:
1. Loading a USD scene into an ovstage Stage
2. Creating tensor bindings for data exchange
3. Writing control inputs using tensor API
4. Running extended simulation
5. Reading physics outputs using tensor API
"""

# @implements REQ-CAPI-OVSTAGE-XFORM-001
# @covers AC-1

import math
from pathlib import Path

import numpy as np

import ovphysx
from ovphysx.samples.python_samples.schema_support import physx_schema_paths
from ovphysx import PhysX
from ovphysx.types import TensorType


_physx_schemas_registered = False


def attach_scene(physx, usd_path, stage_name):
    import ovstage
    from ovphysx.population import physics_population_descs

    if not ovstage.population.available():
        raise RuntimeError("ovstage population bridge is unavailable")

    # Register external PhysX and Newton schemas before the first population.
    global _physx_schemas_registered
    if not _physx_schemas_registered:
        ovstage.population.register_usd_schemas(
            [*[str(p) for p in physx_schema_paths()], str(ovphysx.newton_schema_root())]
        )
        _physx_schemas_registered = True
    stage = ovstage.Stage(stage_name)
    ordinal = 1
    try:
        ovstage.population.open_usd_with_desc(stage, str(usd_path), ordinal=ordinal, time=ovstage.population.DEFAULT_TIME, descs=physics_population_descs(rendering=True))
        stage.advance_write_floor(ordinal=ordinal).wait()
        physx.wait_task(physx.attach_ovstage(stage, read_ordinal=ordinal))
        return stage
    except Exception:
        if physx.is_stage_attached(stage):
            physx.wait_task(physx.detach_ovstage())
        stage.destroy()
        raise


def main():
    PhysX.set_cpu_mode(True)
    physx = PhysX()
    stage = None
    velocity_target_binding = None
    link_pose_binding = None
    optional_pose_binding = None

    try:
        # Prefer package data so a copied sample works. Fall back to the checked-in
        # sample's adjacent data directory when package data is absent.
        usd_path = (
            Path(ovphysx.__file__).resolve().parent
            / "samples"
            / "data"
            / "links_chain_sample.usda"
        )
        if not usd_path.is_file():
            usd_path = Path(__file__).resolve().parent.parent / "data" / "links_chain_sample.usda"
        if not usd_path.is_file():
            raise FileNotFoundError(f"ovphysx sample data is missing: {usd_path}")

        print(f"Loading USD scene through ovstage: {usd_path}")
        stage = attach_scene(physx, usd_path, "ovphysx-tensor-bindings-sample")
        physx.wait_all()

        print("Creating tensor binding for DOF velocity targets...")
        velocity_target_binding = physx.create_tensor_binding(
            pattern="/World/articulation/articulationLink*",
            tensor_type=TensorType.ARTICULATION_DOF_VELOCITY_TARGET,
        )
        print(f"  DOF count: {velocity_target_binding.shape[1]}")

        print("Creating tensor binding for link poses...")
        link_pose_binding = physx.create_tensor_binding(
            pattern="/World/articulation/articulationLink*",
            tensor_type=TensorType.ARTICULATION_LINK_POSE,
        )
        print(f"  Link count: {link_pose_binding.shape[1]}, Pose dims: {link_pose_binding.shape[2]}")

        optional_pose_binding = physx.create_tensor_binding(
            pattern="/World/optionalRigidBodies/*",
            tensor_type=TensorType.RIGID_BODY_POSE,
        )
        if optional_pose_binding.count == 0:
            print("  Optional rigid body pose binding is empty")
        optional_pose_binding.destroy()
        optional_pose_binding = None

        num_dofs = velocity_target_binding.shape[1]
        velocity_targets = np.zeros(velocity_target_binding.shape, dtype=np.float32)
        for i in range(num_dofs):
            velocity_targets[0, i] = 25.0 if i % 2 == 0 else -25.0

        print("Setting DOF velocity targets (alternating +/-25 rad/s)...")
        velocity_target_binding.write(velocity_targets)
        print(f"  Velocity targets: {velocity_targets[0, :5]}... (first 5 DOFs)")

        print("\nRunning 1000 simulation steps...")
        link_poses = np.zeros(link_pose_binding.shape, dtype=np.float32)
        link_count = link_pose_binding.shape[1]
        if link_count < 2:
            raise RuntimeError(f"Fixture must expose more than one articulation link, got {link_count}")

        # Link 0 is the fixed root. This linear fixture's last link is its moving chain tip.
        link_index_to_print = link_count - 1
        initial_printed_position = None
        max_abs_position_delta = 0.0
        motion_tolerance = 1.0e-3
        y_angle_count = 0
        min_printed_y_deg = None
        max_printed_y_deg = None
        y_angle_tolerance_deg = 1.0e-3

        dt = 0.01
        for i in range(1000):
            physx.step(dt)
            physx.wait_all()

            if i % 100 == 0 or i == 999:
                link_pose_binding.read(link_poses)
                displayed_pose = link_poses[0, link_index_to_print]
                if not np.all(np.isfinite(displayed_pose)):
                    raise RuntimeError(
                        f"Selected link {link_index_to_print} has a non-finite pose at step {i}: {displayed_pose}"
                    )

                position = displayed_pose[0:3]
                if initial_printed_position is None:
                    initial_printed_position = position.copy()
                else:
                    # This checks that the displayed link is not static. It does not
                    # require motion after the chain settles.
                    position_delta = float(np.max(np.abs(position - initial_printed_position)))
                    max_abs_position_delta = max(max_abs_position_delta, position_delta)

                px, py, pz = position
                qx, qy, qz, qw = displayed_pose[3:7]
                # World-frame tip rotation about X and Y. Every revolute in this fixture is
                # physics:axis = "Y", so rotation_x stays near zero while rotation_y shows the drive.
                roll_x_rad = math.atan2(
                    2.0 * (qw * qx + qy * qz), 1.0 - 2.0 * (qx * qx + qy * qy)
                )
                deg_x = roll_x_rad * 180.0 / math.pi
                sin_y = max(-1.0, min(1.0, 2.0 * (qw * qy - qz * qx)))
                deg_y = math.asin(sin_y) * 180.0 / math.pi
                if not math.isfinite(deg_y):
                    raise RuntimeError(
                        f"Selected link {link_index_to_print} has a non-finite rotation_y at step {i}: {deg_y}"
                    )
                if min_printed_y_deg is None:
                    min_printed_y_deg = deg_y
                    max_printed_y_deg = deg_y
                else:
                    min_printed_y_deg = min(min_printed_y_deg, deg_y)
                    max_printed_y_deg = max(max_printed_y_deg, deg_y)
                y_angle_count += 1

                print(
                    f"  Step {i:4d}, link {link_index_to_print}: "
                    f"pos=({px:.6f}, {py:.6f}, {pz:.6f}), "
                    f"quat(xyzw)=({qx:.6f}, {qy:.6f}, {qz:.6f}, {qw:.6f}), "
                    f"rotation_x={deg_x:.2f} deg, rotation_y={deg_y:.2f} deg"
                )

        if max_abs_position_delta <= motion_tolerance:
            raise RuntimeError(
                f"Printed link {link_index_to_print} max position delta {max_abs_position_delta:.6f} "
                f"did not exceed motion tolerance {motion_tolerance:.6f}"
            )
        y_angle_span = 0.0 if min_printed_y_deg is None else max_printed_y_deg - min_printed_y_deg
        if y_angle_count < 2 or y_angle_span <= y_angle_tolerance_deg:
            raise RuntimeError(
                f"Printed rotation_y span {y_angle_span:.6f} deg across {y_angle_count} checkpoints "
                f"did not exceed {y_angle_tolerance_deg:.6f} deg"
            )

        print(
            f"\nCompleted 1000 simulation steps successfully! "
            f"Link {link_index_to_print} max position delta: {max_abs_position_delta:.6f}"
        )
    finally:
        if optional_pose_binding is not None:
            optional_pose_binding.destroy()
        if velocity_target_binding is not None:
            velocity_target_binding.destroy()
        if link_pose_binding is not None:
            link_pose_binding.destroy()
        if stage is not None:
            physx.wait_task(physx.detach_ovstage())
            stage.destroy()
        physx.destroy()
        print("Cleanup complete")


if __name__ == "__main__":
    main()
```

### C

Create tensor bindings, write control targets, step, and read back state:

```c
// SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

// NOTE: this sample demonstrates the deprecated tensor-binding API. New code should use the
// session read/write API (ovphysx_read / ovphysx_write).

// NOTE: This file is included verbatim in the documentation via literalinclude.

#include <ovphysx/ovphysx.h>
#include <ovphysx/ovphysx_types.h>
#include "ovstage_sample.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
#error "This file must be compiled as C, not C++"
#endif

#define NUM_LINKS 15
#define NUM_JOINTS 14

static ovphysx_sample_stage_attachment_t g_stage_attachment;

typedef struct TensorBuffer {
    DLTensor tensor;
    void* data;
    int64_t* shape;
} TensorBuffer;

static int check_result(ovphysx_result_t result, const char* context) {
    if (result.status != OVPHYSX_API_SUCCESS) {
        fprintf(stderr, "ERROR in %s: ", context);
        ovphysx_string_t err = ovphysx_get_last_error();
        if (err.ptr && err.length > 0) {
            fprintf(stderr, "%.*s\n", (int)err.length, err.ptr);
        } else {
            fprintf(stderr, "status=%d\n", (int)result.status);
        }
        return 0;
    }
    return 1;
}

static void destroy_tensor(TensorBuffer* t) {
    if (!t) {
        return;
    }
    free(t->data);
    free(t->shape);
    t->data = NULL;
    t->shape = NULL;
}

static TensorBuffer make_tensor_f32_2d(size_t rows, size_t cols) {
    TensorBuffer t;
    memset(&t, 0, sizeof(TensorBuffer));
    t.data = calloc(rows * cols, sizeof(float));
    t.shape = (int64_t*)malloc(sizeof(int64_t) * 2);
    t.shape[0] = (int64_t)rows;
    t.shape[1] = (int64_t)cols;

    t.tensor.data = t.data;
    t.tensor.ndim = 2;
    t.tensor.shape = t.shape;
    t.tensor.strides = NULL;
    t.tensor.byte_offset = 0;
    t.tensor.dtype.code = kDLFloat;
    t.tensor.dtype.bits = 32;
    t.tensor.dtype.lanes = 1;
    t.tensor.device.device_type = kDLCPU;
    t.tensor.device.device_id = 0;
    return t;
}

static TensorBuffer make_tensor_f32_3d(size_t dim0, size_t dim1, size_t dim2) {
    TensorBuffer t;
    memset(&t, 0, sizeof(TensorBuffer));
    t.data = calloc(dim0 * dim1 * dim2, sizeof(float));
    t.shape = (int64_t*)malloc(sizeof(int64_t) * 3);
    t.shape[0] = (int64_t)dim0;
    t.shape[1] = (int64_t)dim1;
    t.shape[2] = (int64_t)dim2;

    t.tensor.data = t.data;
    t.tensor.ndim = 3;
    t.tensor.shape = t.shape;
    t.tensor.strides = NULL;
    t.tensor.byte_offset = 0;
    t.tensor.dtype.code = kDLFloat;
    t.tensor.dtype.bits = 32;
    t.tensor.dtype.lanes = 1;
    t.tensor.device.device_type = kDLCPU;
    t.tensor.device.device_id = 0;
    return t;
}

static int wait_task(ovphysx_instance_handle_t handle, ovphysx_enqueue_result_t task, const char* context) {
    ovphysx_wait_task_result_t wait_result = {0};
    ovphysx_result_t result = ovphysx_wait_task(handle, task, 10ULL * 1000 * 1000 * 1000, &wait_result);

    int has_errors = (wait_result.num_errors > 0);
    ovphysx_destroy_wait_task_result(&wait_result);
    if (has_errors) {
        fprintf(stderr, "ERROR in %s: async operation failed\n", context);
        return 0;
    }
    if (result.status != OVPHYSX_API_SUCCESS) {
        fprintf(stderr, "ERROR in %s: wait failed (status=%d)\n", context, (int)result.status);
        return 0;
    }
    return 1;
}

static int destroy_instance_and_shutdown(ovphysx_instance_handle_t handle) {
    ovphysx_sample_destroy_stage(handle, &g_stage_attachment);
    ovphysx_destroy_instance(handle);
    ovphysx_shutdown();
    return 1;
}

static int run(void) {
    printf("=== ovphysx Articulation Control (C API - Tensor Binding) ===\n");

    ovphysx_result_t result = ovphysx_initialize();
    if (!check_result(result, "initialize")) {
        return 1;
    }

    // 1. Create instance
    ovphysx_instance_handle_t handle = 0;
    result = ovphysx_create_instance(&handle);
    if (!check_result(result, "create_instance")) {
        ovphysx_shutdown();
        return 1;
    }

    printf("Instance created.\n");

    // 2. Populate ovstage from USD and attach it
    memset(&g_stage_attachment, 0, sizeof(g_stage_attachment));
    if (!ovphysx_sample_attach_usd_with_ovstage(
            handle, OVPHYSX_TEST_DATA "/links_chain_sample.usda", &g_stage_attachment)) {
        fprintf(stderr, "Failed to attach ovstage scene\n");
        return destroy_instance_and_shutdown(handle);
    }

    printf("USD scene loaded.\n");

    // 3. Create tensor bindings.
    // 3a. DOF velocity target binding, used to write control targets.
    ovphysx_tensor_binding_handle_t dof_target_binding = 0;
    ovphysx_tensor_binding_desc_t dof_target_desc = {
        .pattern = OVPHYSX_LITERAL("/World/articulation"),
        .tensor_type = OVPHYSX_TENSOR_ARTICULATION_DOF_VELOCITY_TARGET_F32
    };

    result = ovphysx_create_tensor_binding(handle, &dof_target_desc, &dof_target_binding);
    if (!check_result(result, "create DOF target binding")) {
        return destroy_instance_and_shutdown(handle);
    }

    // 3b. Articulation link pose binding, used to read the simulated state.
    ovphysx_tensor_binding_handle_t link_pose_binding = 0;
    ovphysx_tensor_binding_desc_t link_pose_desc = {
        .pattern = OVPHYSX_LITERAL("/World/articulation"),
        .tensor_type = OVPHYSX_TENSOR_ARTICULATION_LINK_POSE_F32
    };

    result = ovphysx_create_tensor_binding(handle, &link_pose_desc, &link_pose_binding);
    if (!check_result(result, "create articulation link pose binding")) {
        return destroy_instance_and_shutdown(handle);
    }

    printf("Tensor bindings created.\n");

    // 4. Query binding specs and allocate tensors
    ovphysx_tensor_spec_t dof_spec, link_pose_spec;

    result = ovphysx_get_tensor_binding_spec(handle, dof_target_binding, &dof_spec);
    if (!check_result(result, "get_tensor_binding_spec (dof target)")) {
        return destroy_instance_and_shutdown(handle);
    }

    result = ovphysx_get_tensor_binding_spec(handle, link_pose_binding, &link_pose_spec);
    if (!check_result(result, "get_tensor_binding_spec (link pose)")) {
        return destroy_instance_and_shutdown(handle);
    }

    printf("\nBinding specs:\n");
    printf("  Articulation DOFs: shape=[%lld, %lld], ndim=%d\n",
           (long long)dof_spec.shape[0], (long long)dof_spec.shape[1], dof_spec.ndim);
    printf("  Articulation link poses: shape=[%lld, %lld, %lld], ndim=%d\n",
           (long long)link_pose_spec.shape[0],
           (long long)link_pose_spec.shape[1],
           (long long)link_pose_spec.shape[2],
           link_pose_spec.ndim);

    // Allocate CPU tensors matching the reported specs.
    const size_t dof_count = (size_t)dof_spec.shape[0];
    const size_t dof_components = (size_t)dof_spec.shape[1];
    const size_t link_pose_batch = (size_t)link_pose_spec.shape[0];
    const size_t link_count = (size_t)link_pose_spec.shape[1];
    const size_t link_pose_components = (size_t)link_pose_spec.shape[2];

    TensorBuffer dof_target_tensor = make_tensor_f32_2d(dof_count, dof_components);
    TensorBuffer link_pose_tensor = make_tensor_f32_3d(link_pose_batch, link_count, link_pose_components);

    // 5. Set initial DOF velocity targets and simulate
    printf("\n=== Setting initial DOF velocity targets ===\n");

    float* dof_target_data = (float*)dof_target_tensor.data;
    for (size_t i = 0; i < dof_count * dof_components; i++) {
        dof_target_data[i] = 0.0f;
    }
    printf("\n=== Writing initial DOF velocity targets ===\n");

    result = ovphysx_write_tensor_binding(handle, dof_target_binding, &dof_target_tensor.tensor, NULL);
    if (!check_result(result, "write initial DOF targets")) {
        destroy_tensor(&dof_target_tensor);
        destroy_tensor(&link_pose_tensor);
        return destroy_instance_and_shutdown(handle);
    }

    // 6. Simulation loop
    const float dt = 1.0f / 60.0f;
    const size_t link_index_to_print = (link_count > 0) ? (link_count - 1) : 0;

    printf("Running 120 simulation steps...\n");
    for (int step = 0; step < 120; ++step) {
        // Every 50 steps flip the target velocity sign, and alternate the
        // direction per DOF so neighbouring joints drive against each other.
        if (step % 50 == 0) {
            float target_vel = ((step / 50) % 2 == 0) ? 50.0f : -50.0f;
            for (size_t i = 0; i < dof_count * dof_components; ++i) {
                dof_target_data[i] = (i % 2 == 0) ? target_vel : -target_vel;
            }

            result = ovphysx_write_tensor_binding(handle, dof_target_binding, &dof_target_tensor.tensor, NULL);
            if (!check_result(result, "write DOF targets")) {
                destroy_tensor(&dof_target_tensor);
                destroy_tensor(&link_pose_tensor);
                return destroy_instance_and_shutdown(handle);
            }
        }

        ovphysx_enqueue_result_t step_result = ovphysx_step(handle, dt);
        if (step_result.status != OVPHYSX_API_SUCCESS) {
            fprintf(stderr, "ERROR in step enqueue (status=%d)\n", (int)step_result.status);
            {
                ovphysx_string_t err = ovphysx_get_last_error();
                if (err.ptr && err.length > 0)
                    fprintf(stderr, "  %.*s\n", (int)err.length, err.ptr);
            }
            destroy_tensor(&dof_target_tensor);
            destroy_tensor(&link_pose_tensor);
            return destroy_instance_and_shutdown(handle);
        }
        if (!wait_task(handle, step_result, "step")) {
            destroy_tensor(&dof_target_tensor);
            destroy_tensor(&link_pose_tensor);
            return destroy_instance_and_shutdown(handle);
        }

        // Read and print the link poses every 30 steps.
        if (step % 30 == 0) {
            result = ovphysx_read_tensor_binding(handle, link_pose_binding, &link_pose_tensor.tensor);
            if (!check_result(result, "read articulation link poses")) {
                destroy_tensor(&dof_target_tensor);
                destroy_tensor(&link_pose_tensor);
                return destroy_instance_and_shutdown(handle);
            }

            const float* link_pose_data = (const float*)link_pose_tensor.data;

            size_t articulation_index = 0;
            size_t link_pose_offset = (articulation_index * link_count + link_index_to_print) * link_pose_components;
            printf("Step %3d | Link %zu pos=(%.3f, %.3f, %.3f) quat=(%.3f, %.3f, %.3f, %.3f)\n",
                   step,
                   link_index_to_print,
                   link_pose_data[link_pose_offset + 0],
                   link_pose_data[link_pose_offset + 1],
                   link_pose_data[link_pose_offset + 2],
                   link_pose_data[link_pose_offset + 3],
                   link_pose_data[link_pose_offset + 4],
                   link_pose_data[link_pose_offset + 5],
                   link_pose_data[link_pose_offset + 6]);

        }
    }

    printf("\n=== Cleanup ===\n");

    destroy_tensor(&dof_target_tensor);
    destroy_tensor(&link_pose_tensor);

    ovphysx_destroy_tensor_binding(handle, dof_target_binding);
    ovphysx_destroy_tensor_binding(handle, link_pose_binding);

    printf("=== Articulation control sample completed successfully ===\n");
    ovphysx_sample_destroy_stage(handle, &g_stage_attachment);
    ovphysx_destroy_instance(handle);
    ovphysx_shutdown();
    printf("Cleanup complete\n");

    return 0;
}

int main(void) {
    int rc = run();
    return rc;
}
```

For GPU tensor bindings with CUDA, refer to `tensor_bindings_gpu_c/` in the samples
directory. GPU dynamics are enabled by default (`physxScene:enableGPUDynamics`
defaults to `true`); set it to `false` to opt into CPU dynamics. For maximum
performance in tensor-heavy loops, GPU dynamics alone is not enough: enable
DirectGPU TensorAPI before creating the `PhysX` instance with
`/physics/suppressReadback=true`. Refer to
[Warmup and Determinism](../developer_guide.md#warmup-and-determinism).

## Empty Optional Bindings

A tensor binding that matches zero physics objects is valid. This is useful when absence
is a legitimate result for the current scene, such as optional assets or broad
inspection queries. Empty bindings remain zero-count views; if topology changes
and matching physics objects are added or recreated, destroy the old binding and create a
new one. For optional queries, keep the default `raise_if_empty=False` and
check `binding.count` before allocating or reading tensors. Use
`raise_if_empty=True` only when zero matches are a configuration error for your
application.

> **Point-instancer limitation.** TensorBindingsAPI does not expose per-instance
> rows for rigid bodies created by `UsdGeom.PointInstancer`. With the default
> `raise_if_empty=False`, a rigid-body binding that targets only the point
> instancer has count zero; the opt-in `raise_if_empty=True` mode raises
> instead. Use the ovstage [output read](../ovstage_integration.md) API
> for simulated instance readback. For control, author the point instancer's
> `positions`, `orientations`, `velocities`, and `angularVelocities` arrays
> through ovstage and pass those control ordinals to `update_from_ovstage()`.
> Use standalone rigid-body prims when per-body tensor bindings are required.

## Binding Lifetime

Tensor bindings are views of the physics objects realized for the current stage.
Create them after loading USD and reuse them across simulation steps. A normal
`step()` or `step_sync()` does not invalidate a binding.

Do not keep cached bindings across application-owned topology changes. Before
`detach_ovstage()`, before removing USD data that contains bound objects, or before
loading or reparsing a stage so bound objects are destroyed and recreated,
destroy cached bindings when practical. If a stale binding survives one of those
lifecycle operations, only destroy it; do not read or write through it. Create a
replacement binding after the lifecycle task completes successfully. A reset
that only writes episode poses does not replace the Stage or its bindings.

`step()` is asynchronous: in-stream tensor reads and writes do not need extra
synchronization, but out-of-stream consumers must call `wait_task()` or
`wait_all()` before reading results. Refer to the
[Execution Model](../developer_guide.md#execution-model) for details.

## Tensor Type Reference

Use this table to pre-allocate tensors without probing `binding.shape` at runtime.
Python callers can also inspect `binding.spec` for the DLPack dtype and layout
returned by `ovphysx_get_tensor_binding_spec()`. Allocate buffers from
`binding.shape` and `binding.dtype`; most tensor types are float32, but runtime
bool bindings such as `TensorType.RIGID_BODY_DISABLE_SIMULATION`,
`TensorType.RIGID_BODY_DISABLE_GRAVITY`, and
`TensorType.ARTICULATION_BODY_DISABLE_GRAVITY` report uint8, as does the
read-only enum binding `TensorType.ARTICULATION_DOF_DRIVE_TYPE`.

Inspect `binding.native_device` before choosing where to allocate. It returns a
Python-owned `DLDevice`: CPU-only property bindings report `kDLCPU` even in a
DirectGPU scene, while other bindings follow their native TensorAPI view. That
view is CUDA for DirectGPU and CPU otherwise, even when the scene uses GPU
dynamics. In C, query the same value with
`ovphysx_get_tensor_binding_native_device()`. This is the no-staging device;
the query does not change existing read/write behavior.

The standalone rigid-body property, articulation DOF/body property, shape
property, and deformable-material tables in
[Tensor Type Reference](#tensor-type-reference) are CPU-only. Their data,
index, and mask buffers must be host-resident even when the simulation runs on
GPU; CUDA and CUDA-managed buffers are rejected rather than copied to host.
Fixed and spatial tendon property tensors use the simulation device instead.

Symbols:
- `N`: rigid body count in the binding
- `A`: articulation count in the binding
- `L`: max link count across matched articulations
- `D`: max DOF count across matched articulations
- `T`: max tendon count across matched articulations (fixed or spatial, depending on type)
- `M`: generalized coordinate count — `numDofs` for fixed-base, `numDofs + 6` for floating-base articulations
- `S`: max collision shape count in the binding — per body for a rigid-body binding, and the total across all links of a matched articulation for an articulation binding (so an articulation's `S` rows span every shape of every link, not one per link)
- `R`, `C`: Jacobian rows and columns — fixed-base: `R=(L-1)*6, C=D`; floating-base: `R=(L-1)*6+6, C=D+6`
- `B`: volume deformable body count in the binding
- `V`: max simulation node count across matched volume deformables
- `Vr`: max rest node count across matched volume deformables
- `E`: max simulation element count across matched volume deformables (tetrahedra, K=4)
- `F`: max collision element count across matched volume deformables; each collision element has four node indices (`K=4`)
- `P`: deformable material count in the binding
- `Bs`: surface deformable body count in the binding
- `Vs`: max simulation node count across matched surface deformables
- `Es`: max simulation element count across matched surface deformables (triangles, K=3)

**Rigid Body State**

These constants expose per-body simulation state on a rigid-body binding:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_RIGID_BODY_POSE_F32` | `(N, 7)` | 2D | yes | yes | `pos.xyz + quat.xyzw` | World-frame pose; writes teleport with `setGlobalPose` and are not kinematic-target control |
| `OVPHYSX_TENSOR_RIGID_BODY_VELOCITY_F32` | `(N, 6)` | 2D | yes | yes | `lin.xyz + ang.xyz` | World-frame linear and angular velocity |
| `OVPHYSX_TENSOR_RIGID_BODY_ACCELERATION_F32` | `(N, 6)` | 2D | yes | no | `lin_acc.xyz + ang_acc.xyz` | World-frame linear and angular acceleration |
| `OVPHYSX_TENSOR_RIGID_BODY_FORCE_F32` | `(N, 3)` | 2D | no | yes | `force.xyz` | Write-only force at center of mass (control input) |
| `OVPHYSX_TENSOR_RIGID_BODY_WRENCH_F32` | `(N, 9)` | 2D | no | yes | `force.xyz + torque.xyz + pos.xyz` | Write-only wrench-at-position in world frame |

**Rigid Body Properties (standalone, non-articulated bodies)**

These constants expose mass, inertia, and runtime flags on standalone rigid bodies:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_RIGID_BODY_MASS_F32` | `(N,)` | 1D | yes | yes | mass scalar | Scalar mass per rigid body |
| `OVPHYSX_TENSOR_RIGID_BODY_INV_MASS_F32` | `(N,)` | 1D | yes | no | inverse mass scalar | Computed from mass; read-only |
| `OVPHYSX_TENSOR_RIGID_BODY_INERTIA_F32` | `(N, 9)` | 2D | yes | yes | row-major 3x3 | Inertia tensor in body frame |
| `OVPHYSX_TENSOR_RIGID_BODY_INV_INERTIA_F32` | `(N, 9)` | 2D | yes | no | row-major 3x3 | Computed from inertia; read-only |
| `OVPHYSX_TENSOR_RIGID_BODY_COM_POSE_F32` | `(N, 7)` | 2D | yes | yes | `pos.xyz + quat.xyzw` | COM local pose in body frame |
| `OVPHYSX_TENSOR_RIGID_BODY_DISABLE_SIMULATION_BOOL` | `(N,)` | 1D | yes | yes | uint8 flag | Nonzero disables simulation at runtime |
| `OVPHYSX_TENSOR_RIGID_BODY_DISABLE_GRAVITY_BOOL` | `(N,)` | 1D | yes | yes | uint8 flag | Nonzero disables gravity at runtime; live PhysX flags only |

Rigid body property tensors in this table are CPU tensors even when the
simulation is running on GPU. State tensors such as pose, velocity,
acceleration, force, and wrench use the binding's native TensorAPI view; query
the binding device rather than inferring it from GPU dynamics.

For Python bindings, `binding.prim_paths` returns row metadata only; tensor
reads and writes keep using the tabulated shapes. Rigid-body bindings return one
rigid-body object path per row. Articulation bindings return one articulation
root object path per `A` row; link names remain available through
`binding.body_names`.

**Rigid Body Shape Properties**

These constants expose per-collision-shape material and offset values on a
rigid-body binding:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_RIGID_BODY_SHAPE_FRICTION_AND_RESTITUTION_F32` | `(N, S, 3)` | 3D | yes | yes | `(static_friction, dynamic_friction, restitution)` | Per-shape material properties |
| `OVPHYSX_TENSOR_RIGID_BODY_CONTACT_OFFSET_F32` | `(N, S)` | 2D | yes | yes | offset scalar per shape | Distance at which contacts are generated |
| `OVPHYSX_TENSOR_RIGID_BODY_REST_OFFSET_F32` | `(N, S)` | 2D | yes | yes | offset scalar per shape | Rest separation between shapes |

Shape property tensors in this table are CPU tensors even when the simulation
is running on GPU.

**Volume Deformable Body State**

Symbols: `B` = volume deformable body count, `V` = max simulation nodes, `Vr` = max rest nodes, `E` = max simulation elements (tetrahedra, K=4), `F` = max collision elements (tetrahedra, K=4).

These constants expose simulation and rest mesh state on volume deformable bodies:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_DEFORMABLE_SIM_NODAL_POSITION_F32` | `(B, V, 3)` | 3D | yes | yes | `pos.xyz` | Simulation mesh node positions |
| `OVPHYSX_TENSOR_DEFORMABLE_SIM_NODAL_VELOCITY_F32` | `(B, V, 3)` | 3D | yes | yes | `vel.xyz` | Simulation mesh node velocities |
| `OVPHYSX_TENSOR_DEFORMABLE_SIM_KINEMATIC_TARGET_F32` | `(B, V, 4)` | 3D | yes | yes | `pos.xyz + flag` | Simulation mesh kinematic targets |
| `OVPHYSX_TENSOR_DEFORMABLE_REST_NODAL_POSITION_F32` | `(B, Vr, 3)` | 3D | yes | no | `pos.xyz` | Rest mesh node positions |
| `OVPHYSX_TENSOR_DEFORMABLE_SIM_ELEMENT_INDICES_S32` | `(B, E, 4)` | 3D | yes | no | int32 node indices | Tetrahedral simulation element connectivity |
| `OVPHYSX_TENSOR_DEFORMABLE_COLLISION_ELEMENT_INDICES_S32` | `(B, F, K)` | 3D | yes | no | int32 node indices | Collision element connectivity; K=4 for volume tetmesh |

Volume deformable body tensors require DirectGPU mode. Enable
`/physics/suppressReadback=true` before constructing the `PhysX` instance.

**Surface Deformable Body State**

Symbols: `Bs` = surface deformable body count, `Vs` = max simulation nodes, `Vr` = max rest nodes, `Es` = max simulation elements (triangles, K=3).

These constants expose simulation and rest mesh state on surface deformable bodies:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_SURFACE_DEFORMABLE_SIM_POSITION_F32` | `(Bs, Vs, 3)` | 3D | yes | yes | `pos.xyz` | Simulation mesh node positions |
| `OVPHYSX_TENSOR_SURFACE_DEFORMABLE_SIM_VELOCITY_F32` | `(Bs, Vs, 3)` | 3D | yes | yes | `vel.xyz` | Simulation mesh node velocities |
| `OVPHYSX_TENSOR_SURFACE_DEFORMABLE_REST_POSITION_F32` | `(Bs, Vr, 3)` | 3D | yes | no | `pos.xyz` | Rest mesh node positions |
| `OVPHYSX_TENSOR_SURFACE_DEFORMABLE_SIM_ELEMENT_INDICES_S32` | `(Bs, Es, 3)` | 3D | yes | no | int32 node indices | Triangular simulation element connectivity |

Surface deformable body tensors require DirectGPU mode. Enable
`/physics/suppressReadback=true` before constructing the `PhysX` instance.

**Deformable Material Properties**

These constants expose per-material friction and elasticity values on a
deformable-material binding:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_DEFORMABLE_MATERIAL_DYNAMIC_FRICTION_F32` | `(P,)` | 1D | yes | yes | scalar | Dynamic friction per deformable material |
| `OVPHYSX_TENSOR_DEFORMABLE_MATERIAL_YOUNGS_MODULUS_F32` | `(P,)` | 1D | yes | yes | scalar | Young's modulus per deformable material |
| `OVPHYSX_TENSOR_DEFORMABLE_MATERIAL_POISSONS_RATIO_F32` | `(P,)` | 1D | yes | yes | scalar | Poisson's ratio per deformable material |

Deformable material property tensors in this table are CPU tensors even when
the simulation is running on GPU.

**Articulation Root State**

These constants expose root-body pose, velocity, and center-of-mass values, one
row per articulation:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_ROOT_POSE_F32` | `(A, 7)` | 2D | yes | yes | `pos.xyz + quat.xyzw` | Root body transform in the exposed view world frame |
| `OVPHYSX_TENSOR_ARTICULATION_ROOT_VELOCITY_F32` | `(A, 6)` | 2D | yes | yes | `lin.xyz + ang.xyz` | Root body velocity per articulation |
| `OVPHYSX_TENSOR_ARTICULATION_MASS_CENTER_WORLD_F32` | `(A, 3)` | 2D | yes | no | `pos.xyz` | Articulation COM in the exposed view world frame; subspace origin removed |
| `OVPHYSX_TENSOR_ARTICULATION_MASS_CENTER_LOCAL_F32` | `(A, 3)` | 2D | yes | no | `pos.xyz` | Articulation COM in the root link's center-of-mass (mass) frame, not its actor/prim frame |

**Articulation Link State**

These constants expose per-link state and the write-only external wrench:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_LINK_POSE_F32` | `(A, L, 7)` | 3D | yes | no | `pos.xyz + quat.xyzw` | Per-link pose; padded links are zero |
| `OVPHYSX_TENSOR_ARTICULATION_LINK_VELOCITY_F32` | `(A, L, 6)` | 3D | yes | no | `lin.xyz + ang.xyz` | Per-link velocity; read-only |
| `OVPHYSX_TENSOR_ARTICULATION_LINK_ACCELERATION_F32` | `(A, L, 6)` | 3D | yes | no | `lin_acc.xyz + ang_acc.xyz` | Per-link linear and angular acceleration; read-only |
| `OVPHYSX_TENSOR_ARTICULATION_LINK_WRENCH_F32` | `(A, L, 9)` | 3D | no | yes | `force.xyz + torque.xyz + pos.xyz` | Write-only per-link external wrench |

**Articulation DOF State and Control**

These constants expose joint-space state and the drive targets that control it,
in articulation DOF order:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_DOF_POSITION_F32` | `(A, D)` | 2D | yes | yes | joint position scalar per DOF | Joint-space position in articulation DOF order |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_VELOCITY_F32` | `(A, D)` | 2D | yes | yes | joint velocity scalar per DOF | Joint-space velocity in articulation DOF order |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_POSITION_TARGET_F32` | `(A, D)` | 2D | yes | yes | target position scalar per DOF | Position-control targets |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_VELOCITY_TARGET_F32` | `(A, D)` | 2D | yes | yes | target velocity scalar per DOF | Velocity-control targets |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_ACTUATION_FORCE_F32` | `(A, D)` | 2D | yes | yes | actuation scalar per DOF | Readback is from staging buffer; can differ from solver-applied force |

**Articulation DOF Properties**

These constants expose the per-DOF drive gains, limits, and clamps:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_DOF_STIFFNESS_F32` | `(A, D)` | 2D | yes | yes | stiffness scalar per DOF | PD position-control stiffness |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_DAMPING_F32` | `(A, D)` | 2D | yes | yes | damping scalar per DOF | PD velocity-control damping |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_LIMIT_F32` | `(A, D, 2)` | 3D | yes | yes | `(lower, upper)` per DOF | Joint position limits |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_MAX_VELOCITY_F32` | `(A, D)` | 2D | yes | yes | max velocity scalar per DOF | Per-DOF velocity clamp |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_MAX_FORCE_F32` | `(A, D)` | 2D | yes | yes | max force scalar per DOF | Per-DOF force/torque clamp |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_ARMATURE_F32` | `(A, D)` | 2D | yes | yes | armature scalar per DOF | Added inertia at each DOF |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_FRICTION_PROPERTIES_F32` | `(A, D, 3)` | 3D | yes | yes | `(static, dynamic, viscous)` per DOF | Friction coefficients at each DOF |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_DRIVE_TYPE_U8` | `(A, D)` | 2D | yes | no | uint8 per DOF | `0`=none, `1`=force, `2`=acceleration; read-only, padded DOF columns read 0 |

**Articulation Body Properties**

These constants expose per-link mass, inertia, and gravity flags:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_BODY_MASS_F32` | `(A, L)` | 2D | yes | yes | mass scalar per link | Scalar mass per articulation link |
| `OVPHYSX_TENSOR_ARTICULATION_BODY_COM_POSE_F32` | `(A, L, 7)` | 3D | yes | yes | `pos.xyz + quat.xyzw` | COM local pose in body frame per link |
| `OVPHYSX_TENSOR_ARTICULATION_BODY_INERTIA_F32` | `(A, L, 9)` | 3D | yes | yes | row-major 3x3 | Inertia tensor in COM frame per link |
| `OVPHYSX_TENSOR_ARTICULATION_BODY_INV_MASS_F32` | `(A, L)` | 2D | yes | no | inverse mass scalar per link | Computed from mass; read-only |
| `OVPHYSX_TENSOR_ARTICULATION_BODY_INV_INERTIA_F32` | `(A, L, 9)` | 3D | yes | no | row-major 3x3 | Computed from inertia; read-only |
| `OVPHYSX_TENSOR_ARTICULATION_BODY_DISABLE_GRAVITY_BOOL` | `(A, L)` | 2D | yes | yes | uint8 flag per link | Nonzero disables gravity per link at runtime; padded link columns ignored on write |

**Articulation Shape Properties**

These constants expose per-collision-shape material and offset values on an
articulation binding:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_SHAPE_FRICTION_AND_RESTITUTION_F32` | `(A, S, 3)` | 3D | yes | yes | `(static_friction, dynamic_friction, restitution)` | Per-shape material properties across all links of the articulation |
| `OVPHYSX_TENSOR_ARTICULATION_CONTACT_OFFSET_F32` | `(A, S)` | 2D | yes | yes | offset scalar per shape | Distance at which contacts are generated |
| `OVPHYSX_TENSOR_ARTICULATION_REST_OFFSET_F32` | `(A, S)` | 2D | yes | yes | offset scalar per shape | Rest separation between shapes |

Shape property tensors in this table are CPU tensors even when the simulation
is running on GPU.

**Articulation Inverse Dynamics Queries (read-only)**

These read-only constants expose the derived dynamics quantities computed by the
solver:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_JACOBIAN_F32` | `(A, R, C)` | 3D | yes | no | row-major | Refer to `R` and `C` in the [Tensor Type Reference](#tensor-type-reference) symbol list |
| `OVPHYSX_TENSOR_ARTICULATION_MASS_MATRIX_F32` | `(A, M, M)` | 3D | yes | no | row-major square | Generalized mass matrix |
| `OVPHYSX_TENSOR_ARTICULATION_CORIOLIS_AND_CENTRIFUGAL_FORCE_F32` | `(A, M)` | 2D | yes | no | force scalar per generalized coordinate | Combined Coriolis and centrifugal forces |
| `OVPHYSX_TENSOR_ARTICULATION_GRAVITY_FORCE_F32` | `(A, M)` | 2D | yes | no | force scalar per generalized coordinate | Gravity compensation forces |
| `OVPHYSX_TENSOR_ARTICULATION_LINK_INCOMING_JOINT_FORCE_F32` | `(A, L, 6)` | 3D | yes | no | `force.xyz + torque.xyz` | Incoming joint force and torque per link |
| `OVPHYSX_TENSOR_ARTICULATION_DOF_PROJECTED_JOINT_FORCE_F32` | `(A, D)` | 2D | yes | no | scalar per DOF | Projected joint forces |

The generalized joint coordinates in these inverse dynamics tensors use the direction
authored by each USD joint relationship: the sign is positive when `body0` is
the articulation parent and negative when `body1` is the parent. If `S_dof` is
the diagonal matrix of those signs, use `T=S_dof` for a fixed base and
`T=diag(I6,S_dof)` for a floating base. The returned values are
`J=J_physx*T`, `M=T*M_physx*T`, `c=T*c_physx`, and `g=T*g_physx`. The packed
centroidal result follows `[A|b]=[A_physx*T|b_physx]`, so its six root columns
and bias column are unchanged. Angular generalized-coordinate dimensions use
radians and receive no degree conversion; prismatic and floating-translation
dimensions retain their linear units.

**Fixed Tendon Properties**

These constants expose per-tendon gains, limits, and lengths on articulations
that author fixed tendons:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_STIFFNESS_F32` | `(A, T)` | 2D | yes | yes | stiffness scalar per tendon | Requires articulation with fixed tendons |
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_DAMPING_F32` | `(A, T)` | 2D | yes | yes | damping scalar per tendon | Requires articulation with fixed tendons |
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_LIMIT_STIFFNESS_F32` | `(A, T)` | 2D | yes | yes | limit stiffness scalar per tendon | Requires articulation with fixed tendons |
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_LIMIT_F32` | `(A, T, 2)` | 3D | yes | yes | `(lower, upper)` per tendon | Fixed tendon position limits |
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_REST_LENGTH_F32` | `(A, T)` | 2D | yes | yes | rest length scalar per tendon | Requires articulation with fixed tendons |
| `OVPHYSX_TENSOR_ARTICULATION_FIXED_TENDON_OFFSET_F32` | `(A, T)` | 2D | yes | yes | offset scalar per tendon | Requires articulation with fixed tendons |

**Spatial Tendon Properties**

These constants expose per-tendon gains and offsets on articulations that author
spatial tendons:

| Constant | Shape | Dimensionality | Read | Write | Component layout | Behavioral note |
|---|---|---|---|---|---|---|
| `OVPHYSX_TENSOR_ARTICULATION_SPATIAL_TENDON_STIFFNESS_F32` | `(A, T)` | 2D | yes | yes | stiffness scalar per tendon | Requires articulation with spatial tendons |
| `OVPHYSX_TENSOR_ARTICULATION_SPATIAL_TENDON_DAMPING_F32` | `(A, T)` | 2D | yes | yes | damping scalar per tendon | Requires articulation with spatial tendons |
| `OVPHYSX_TENSOR_ARTICULATION_SPATIAL_TENDON_LIMIT_STIFFNESS_F32` | `(A, T)` | 2D | yes | yes | limit stiffness scalar per tendon | Requires articulation with spatial tendons |
| `OVPHYSX_TENSOR_ARTICULATION_SPATIAL_TENDON_OFFSET_F32` | `(A, T)` | 2D | yes | yes | offset scalar per tendon | Requires articulation with spatial tendons |

For canonical enum definitions and low-level semantics, refer to `include/ovphysx/ovphysx_legacy_types.h`.

## Result

After this tutorial, you can create tensor bindings, push batched simulation inputs, and read back batched results. For new code, prefer the session read/write API — refer to [Migrating off Tensor Bindings](../tensor_binding_migration.md).

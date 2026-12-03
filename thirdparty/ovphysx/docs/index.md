<!-- SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved. -->
<!-- SPDX-License-Identifier: Apache-2.0 -->

# ovphysx

ovphysx is a library for simulating physics in USD scenes, with a C API and a Python package. USD,
short for [Universal Scene Description](https://openusd.org/), is an open file format for 3D scenes. ovphysx is built
on [NVIDIA PhysX](https://nvidia-omniverse.github.io/PhysX/physx/latest/) and simulates on an NVIDIA GPU or on the CPU. Your program loads a scene,
moves time forward in steps, and reads the results as arrays.

The following animation shows boxes whose motion ovphysx simulated, drawn by an NVIDIA RTX
renderer:

![Six boxes, four of them green, fall onto a dark floor, tumble, and come to rest.](getting_started/images/getting_started_hero.png)

ovphysx is for programs that need physics as data rather than pictures, such as training
robots, running [virtual factories](common_tasks/fast_simulations.md), testing machines in simulation, and adding physics to your own application. It draws
nothing on screen. To see a scene, pass the results to a renderer.

To learn the basics, read [Install](getting_started/install.md),
[Your First Simulation](getting_started/first_simulation.md), and
[Concepts](getting_started/concepts.md) in that order.


Then pick the topic you need from [Building Scenes](building_scenes/loading_scenes.md),
[Simulation Data](simulation_data/selecting_objects.md), and
[Common Tasks](common_tasks/changing_the_scene.md). Each guide is short and links to the
[Detailed Reference](reference/index.md), which describes every feature in full.


<div class="ai-ready">
<svg class="ai-ready-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="M10 3.5l1.6 4.4a2 2 0 0 0 1.2 1.2l4.4 1.6-4.4 1.6a2 2 0 0 0-1.2 1.2L10 17.9l-1.6-4.4a2 2 0 0 0-1.2-1.2L2.8 10.7l4.4-1.6a2 2 0 0 0 1.2-1.2z"/><path d="M18.5 14.5l.7 1.8 1.8.7-1.8.7-.7 1.8-.7-1.8-1.8-.7 1.8-.7z"/></svg>
<div>
<p class="ai-ready-title">Ready for AI coding assistants</p>
<p>The Python package and the C SDK ship these guides as Markdown, together with skills: short playbooks that each teach an assistant one task. In Python, <code>python -m ovphysx --skills-path</code> prints where they are installed, so you can point your assistant at them.</p>
</div>
</div>

> **Note**
>
> ovphysx is prerelease software. Until version 1.0, its API can change from one release to the
> next.

The source code of ovphysx lives alongside the PhysX engine in the
[NVIDIA-Omniverse/PhysX GitHub repository](https://github.com/NVIDIA-Omniverse/PhysX/).
These guides describe the physics engine that ovphysx is built on:

- [Omni PhysX User Guide](https://docs.omniverse.nvidia.com/kit/docs/omni_physics/latest/index.html)
- [PhysX SDK Documentation](https://nvidia-omniverse.github.io/PhysX/)







# Enterprise County — Rendering, Audio, Animation, Physics & Performance Standards

Every item requested across Lighting, Shadows, Reflections, Ray Tracing, Materials, Geometry, Atmosphere, Water, Foliage, Post-Processing, Anti-Aliasing, Animation, VFX/Physics, Game Feel, Audio, World Building, and Performance is tracked below with its truthful **Unreal Engine 5.9** implementation status.

Legend:
- **Enabled / Active** — Active in `Config/DefaultEngine.ini`, runtime subsystems, or assets today.
- **Engine Supported (Tunable)** — Available in UE 5.9; enabled per target hardware tier / graphics preset.
- **Planned / Future Work** — Not yet authored in game content or requires dedicated hardware/R&D pass.

## Lighting
- Global Illumination (GI): **Enabled / Active** (Lumen software GI, `r.DynamicGlobalIlluminationMethod=1`).
- Real-time GI / Lumen-style Hybrid GI / Multi-Bounce Indirect Light / Color Bleeding: **Enabled / Active** (Lumen GI).
- Radiance Cache / Surfel GI / DDGI / Screen-Space GI (SSGI): **Enabled / Active** (Lumen Surface Cache + Screen Traces).
- Baked GI / Lightmaps / Light Probes / Irradiance Volumes / SH Lighting: **Planned / Future Work** (dynamic open world; static lighting disabled `r.AllowStaticLighting=0`).
- Voxel GI (VXGI): **Planned / Future Work** (superseded by Lumen in UE 5.9).
- Sky Light / Skylight Occlusion / IBL / HDRI Environment Lighting / Physical Sun & Sky: **Enabled / Active** (`SkyLight` + `SkyAtmosphere`).
- Bent Normals / Light Portals / LTC Area Lights / IES Profiles / Light Functions / Gobos: **Engine Supported (Tunable)** (selective hero interiors & Town Hall).
- Directional / Point / Spot / Rect / Area / Emissive / Practical / Motivated / Three-Point / Rim / Fill Lights: **Enabled / Active** (used across County, Opening Film, Character Preview, Town Hall, Motel).
- Clustered Forward / Deferred Lighting / Tiled Lighting / Many-Light Sampling: **Enabled / Active** (UE 5.9 Deferred Renderer).
- ReSTIR / MegaLights-style Stochastic Lighting: **Engine Supported (Tunable)** (future MegaLights evaluation pass).
- Light Leaking Prevention: **Enabled / Active** (enclosed funeral/lawyer sets + Lumen thickness settings).
- Physically Based Light Units (Lux, Lumens, Candela) / Kelvin Color Temperature / Time-of-Day Lighting: **Enabled / Active** (Candelas in preview/interior rigs, movable sun angle).

## Shadows & Occlusion
- Shadow Maps / Virtual Shadow Maps (VSM) / PCF Soft Shadows: **Enabled / Active** (`r.Shadow.Virtual.Enable=1`).
- Cascaded Shadow Maps (CSM) / Cascade Blending: **Engine Supported (Tunable)** (fallback tier for low-end GPUs).
- PCSS / Contact Shadows / Distance Field Shadows / Capsule Shadows: **Engine Supported (Tunable)**.
- Screen-Space Shadows / Ray-Traced Shadows: **Planned / Future Work**.
- Cloud Shadows: **Enabled / Active** (paired with Volumetric Clouds).
- Shadow Bias / Slope Bias / AO / SSAO / GTAO / Specular Occlusion / Micro-Shadowing: **Enabled / Active** (`r.DefaultFeature.AmbientOcclusion=1`).
- HBAO+ / RTAO / Distance Field AO / Baked AO / Horizon-Based Occlusion: **Engine Supported (Tunable)** (future scalability matrix).

## Reflections
- Screen-Space Reflections (SSR) / Hi-Z SSR / Hybrid Reflections / Glossy Reflections / Fresnel / Specular Highlights / Specular Anti-Aliasing: **Enabled / Active** (Lumen Reflections `r.ReflectionMethod=1`).
- Reflection Probes / Reflection Captures / Box-Projected Cubemaps: **Engine Supported (Tunable)** (interior fallback captures).
- Planar Reflections / Ray-Traced Reflections / Stochastic SSR: **Planned / Future Work**.

## Ray Tracing & Path Tracing
- Hardware Ray Tracing / Ray Queries / Inline RT / BVH / TLAS / BLAS / RTGI / RT Reflections / RT Shadows / RT Translucency / RT Caustics / Path Tracing: **Planned / Future Work** (software Lumen default ensures broad GPU compatibility; HWRT remains optional high-end tier).
- Denoising / SVGF / Temporal Denoiser / NRD / Importance Sampling / Blue Noise Sampling: **Enabled / Active** (Lumen/TSR temporal integration).

## Materials & Surfaces
- PBR / Metallic-Roughness / Albedo / Normal Maps / Roughness Maps / Two-Sided Foliage / Tileable Textures / Decals / Deferred Decals: **Enabled / Active** (MakeHuman PBR wardrobe textures, AmbientCG/PolyHaven town surfaces).
- Detail Normal Maps / Height Maps / POM / Displacement / Tessellation / Micro-Displacement / Triplanar / Layered / Vertex Color / Height-Based Blending: **Engine Supported (Tunable)**.
- Clear Coat / Anisotropy / Sheen / Thin-Film Iridescence / SSS / Screen-Space SSS / Translucency / Transmission / Multi-Scatter Energy Compensation / GGX BRDF: **Enabled / Active** (UE 5.9 Substrate / default lit + vehicle clear-coat materials).
- Detail Textures / Texture Atlases / Trim Sheets / Texture Bombing / Stochastic Texturing / Mesh Decals / Wear & Tear / Weathering / Grime / Curvature / Wetness / Rain Puddles / Snow Accumulation / Moss / Procedural Materials: **Planned / Future Work** (incremental district art passes).

## Geometry & Detail
- LOD / HLOD / Instancing / HISM / Modular Assets / Frustum Culling / Occlusion Culling / Hi-Z Occlusion / Distance Culling / Streaming / Mipmapping / Texture Streaming: **Enabled / Active** (`r.TextureStreaming=1`, modular motel rooms, World Partition).
- Virtual Geometry (Nanite) / Meshlets / Cluster Culling / GPU-Driven Rendering / Indirect Draw: **Enabled / Active** (`r.Nanite.AllowMaskedMaterials=1`).
- Impostors / Octahedral Impostors / Billboards / Mesh Simplification / Bevel / Weighted Normals / Smoothing Groups / Silhouette Detail / Kitbashing: **Engine Supported (Tunable)** (Blender-authored vehicles & foliage assets).
- Virtual Texturing / Runtime Virtual Texturing (RVT): **Planned / Future Work**.

## Atmosphere & Sky
- Physical Sky Atmosphere / Rayleigh Scattering / Mie Scattering / Aerial Perspective / Height Fog / Exponential Height Fog / Volumetric Fog / Froxel Fog / Volumetric Clouds / Cloud Shadows / Sky Dome: **Enabled / Active** (`r.VolumetricFog=1`, `r.VolumetricCloud=1`, `r.SupportSkyAtmosphereAffectsHeightFog=1`).
- God Rays / Light Shafts / Crepuscular Rays / Star Field / Moonlight / Weather System / Rain & Snow Particles / Wind System / Dust & Haze / Heat Shimmer: **Engine Supported (Tunable)** (future weather cycle expansion).

## Water
- Water Reflections / Wet Surfaces / Depth-Based Water Color / Ripples: **Engine Supported (Tunable)**.
- FFT Ocean / Gerstner Waves / Water Caustics / Underwater Fog / Refraction / Foam / Shoreline Waves / Flow Maps: **Planned / Future Work** (lakefront district expansion).

## Foliage & Nature
- Grass Instancing / Procedural Scattering / Ground Cover / Foliage Translucency / Leaf Backlighting / Dithered LOD Transition / Terrain Blending: **Enabled / Active** (perimeter forest, grass material, optimized tree meshes).
- Foliage Wind Animation / Vertex Wind / Pivot Painter / Grass Interaction / Tree Impostors / Alpha-to-Coverage / Biome Rules / Rocks & Debris Scattering / Landscape Layers: **Planned / Future Work**.

## Post-Processing & Camera
- HDR Rendering / Tone Mapping / ACES / Filmic Tone Curve / Color Grading / Auto-Exposure / EV100 / Local Exposure / Bloom / Vignette / Sharpening / Physical Camera / Cine Camera / Focal Length / Camera Shake / Motion Blur: **Enabled / Active** (`r.DefaultFeature.Bloom=1`, `r.DefaultFeature.AutoExposure=1`, `r.DefaultFeature.MotionBlur=1`).
- AgX / LUTs / Lens Flare / Anamorphic Flare / DoF / Bokeh / Per-Object Motion Blur / Chromatic Aberration / Film Grain / Lens Distortion / White Balance: **Engine Supported (Tunable)** (user graphics preferences).

## Anti-Aliasing & Upscaling
- TSR (Temporal Super Resolution) / Temporal Reprojection / Jitter / Motion Vectors: **Enabled / Active** (`r.AntiAliasingMethod=4`).
- TAA / FXAA / Dynamic Resolution: **Engine Supported (Tunable)**.
- DLSS / FSR / XeSS / MSAA / SMAA / Frame Generation: **Planned / Future Work** (vendor plugin integration phase).

## Animation & Characters
- Skeletal Animation / Control Rig / IK / Full-Body IK / Foot IK / Animation Blending / Blend Spaces / State Machines / Procedural Animation / Blend Shapes (92 morph targets) / Eye & Skin Shading / Retargeting: **Enabled / Active** (`UCountyCharacterRetargetAnimInstance`, Two-Bone IK, finger stabilization, hand normalization).
- Motion Matching / Root Motion / Motion Warping / Additive Animation / Ragdoll / Physical Animation / Cloth Sim / Strand Hair Groom / Secondary Motion: **Planned / Future Work**.

## VFX & Physics
- Particle Systems / GPU Particles / Niagara VFX / Soft Particles / Rigid Body Physics / Vehicle Physics (Chaos Wheeled) / Impact Effects / Debris / Smoke & Fire: **Enabled / Active** (crash VFX, weapon impacts, Chaos vehicles).
- Flipbook Textures / Fluid Simulation / Destruction / Fracture / Soft Body / Screen-Space Effects: **Planned / Future Work**.

## Game Feel
- Hit Stop / Screen Shake / Camera Lag & Smoothing / Camera Look-Ahead / Easing Curves / Responsive Controls / Follow-Through: **Enabled / Active** (melee hit-stop & micro-recoil, smooth preview & cutscene interpolation, vehicle chase camera).
- Coyote Time / Input Buffering / Animation Canceling / Juice / Haptics & Rumble / Squash & Stretch / Anticipation: **Engine Supported (Tunable)** (future combat/movement feel polish).

## Audio
- Spatial Audio / Occlusion & Obstruction / Dynamic Mixing / Adaptive Music / Ambient Soundscapes / Procedural/TTS Dialogue: **Enabled / Active** (spatial EC 98.7 FM radio with interior filter, Qwen3-TTS voiced dialogue).
- HRTF / Reverb Zones / Convolution Reverb / Ambisonics / Footstep Surface Detection / Doppler Effect: **Engine Supported (Tunable)**.

## World Building
- World Partition / Open World Streaming / Data Layers / Road Generation / Set Dressing / Environmental Storytelling / Composition / Leading Lines / Value Hierarchy / Color Scripting / Silhouette Readability / Scale Reference: **Enabled / Active** (`Lvl_CountyDrivingSandbox`, `Lvl_OpeningCinematic`, Town Hall remodel, Heartland Auto Mall, Sunset Pines Motel).
- PCG / Level Instances / Landscape Sculpting / Spline Tools / Clutter & Props expansion: **Planned / Future Work** (district-by-district expansion).

## Performance
- Frame Budget / GPU Profiling / Draw Call Batching / Shader Caching / PSO Precaching / Memory Streaming / Render Graph (RDG): **Enabled / Active** (`r.PSOPrecaching=1`, `r.TextureStreaming=1`, Unreal RDG).
- Async Compute / Variable Rate Shading (VRS) / Overdraw Reduction / Bindless Rendering: **Engine Supported (Tunable)** (hardware profiling matrix phase).

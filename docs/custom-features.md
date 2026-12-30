# Custom `bgfx` Fork

This branch (`reflet`) is the dedicated `bgfx` fork maintained for the [Reflet](https://github.com/reflet-cpp/reflet) 2D UI and vector graphics engine and [reflet-buildtools](https://github.com/reflet-cpp/reflet-buildtools). It replaces the former patch series in `forma/third_party/patches/bgfx/` and `reflet-buildtools/patches/bgfx/`.

## Upstream Base & Specialization

- **Upstream repository:** `https://github.com/bkaradzic/bgfx`
- **Base commit:** `177faf1c8475f05f240e5d8c8e32c9785ad12af7` (`BGFX_API_VERSION 178`)
- **Primary target:** Allocation-free warm-frame 2D UI composition, SDF/MTSDF rendering, tile-local backdrop effects, bindless sprite/text batching, hardware compute pipelines, and precompiled shader workflows via `refletc` + `shaderc`.
- **Default behavior:** Every Reflet optimization macro defaults to `0` so upstream behavior is preserved unless explicitly opted in by the build.

## Public API Additions

- `bgfx::DamageRect` and `bgfx::setSwapChainDamageRects(FrameBufferHandle, const DamageRect*, uint16_t)` — swap-chain partial-present damage rectangles in physical pixels (main or secondary swap chains).
- `bgfx::SpecializationConstant` and `bgfx::createShader(const Memory*, const SpecializationConstant*, uint8_t)` — up to `16` pipeline specialization constants (Vulkan `VkSpecializationInfo` + Metal `MTL::FunctionConstantValues`, hashed into `m_hash`; other backends fall back cleanly to the unspecialized shader).
- `bgfx::getTextureBindlessIndex(TextureHandle)` — returns the bindless descriptor index when `BGFX_CAPS_TEXTURE_BINDLESS` is supported, or `UINT32_MAX`.
- `BGFX_STATE_LOCAL_READ_BARRIER` (`UINT64_C(0x0800000000000000)`) — emits a tile-local framebuffer/texture read barrier before draw (never part of the PSO hash).
- `BGFX_TEXTURE_INPUT_ATTACHMENT` (`UINT64_C(0x0080000000000000)`) — opt-in flag enabling `VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT` on render targets (kept opt-in to preserve DCC compression on AMD RADV NAVI10).
- `BGFX_CAPS_LOCAL_READ` (`0x0000000080000000`), `BGFX_CAPS_TEXTURE_BARRIER` (`0x0000000100000000`), `BGFX_CAPS_TEXTURE_BINDLESS` (`0x0000000200000000`).
- `include/bgfx/gl.h` — minimal public GL helper header.

## Configuration Macros (`src/config.h`)

All `BGFX_CONFIG_*` macros default to `0`:

| Macro | Purpose |
| --- | --- |
| `BGFX_CONFIG_FAST_MONOTONIC_SORT` | Fast path when submit keys are already monotonically ordered. |
| `BGFX_CONFIG_FAST_DEDUP_BIND` | Fast deduplication of redundant uniform/sampler/buffer bindings. |
| `BGFX_CONFIG_VK_SYNC2_BARRIERS` | Vulkan `VK_KHR_synchronization2` barrier emission. |
| `BGFX_CONFIG_VK_MERGE_RENDERPASS` | Merges consecutive compatible Vulkan render passes. |
| `BGFX_CONFIG_LOCAL_READ_BARRIER` | Emits tile-local input-attachment/framebuffer read barriers. |
| `BGFX_CONFIG_VK_FAST_SUBMIT` | Low-overhead Vulkan command submission path. |
| `BGFX_CONFIG_VK_DYNAMIC_RENDERING` | Vulkan `VK_KHR_dynamic_rendering` + `VK_KHR_dynamic_rendering_local_read`. |
| `BGFX_CONFIG_VK_REBAR_UPLOAD` | ReBAR/UMA zero-copy host-visible buffer upload path. |
| `BGFX_CONFIG_VK_EXTENDED_DYNAMIC_STATE` | `VK_EXT_extended_dynamic_state` pipeline state reduction. |
| `BGFX_CONFIG_VK_ASYNC_TRANSFER` | Opt-in async transfer queue with 4-slot command pool/buffer ring (`kMaxAsyncTransferSlots = 4`). |
| `BGFX_CONFIG_MTL_SET_BYTES` | Uses Metal inline `setVertexBytes` / `setFragmentBytes` / compute `setBytes` for uniform blocks `<= 4096 B` (bypassing `m_uniformScratchBuffer`). |
| `BGFX_CONFIG_GL_FAST_SUBMIT` | OpenGL 4.6/GLES shadow state cache, FBO elision, DSA, 3-slot persistent coherent ring buffer, shadow uniform cache, parallel shader compile. |
| `BGFX_CONFIG_VIDEO_{H264,H265,VP9,AV1}` | Per-codec hardware video decode gates (default to `BGFX_CONFIG_VIDEO`). |
| `BGFX_CONFIG_MAX_VIEWS` | Made overridable (power of 2 in `[64, 4096]`, default `4096`). |

## Backend Optimizations

- **Core (`src/bgfx.cpp`, `src/bgfx_p.h`):** Monotonic sort fast path, fast bind deduplication, alias-aware `submitBlit()` barrier, optional static frame storage, and `dbgTextRender*` stripping when unused.
- **Vulkan (`src/renderer_vk.{h,cpp}`):** Uniform scratch deduplication + `VK_KHR_push_descriptor`, `VkPushConstantRange` + `vkCmdPushConstants` support for `kUniformPushConstantBit` (`<= 128 B`), ReBAR/UMA upload, global `VkPipelineCache` disk persistence, `VK_EXT_extended_dynamic_state`, `VK_KHR_dynamic_rendering_local_read` (`SubpassLoad()`), `VK_KHR_timeline_semaphore`, `VK_KHR_incremental_present` + `VK_EXT_present_wait`, `VK_EXT_descriptor_indexing` bindless textures, and 4-slot async transfer ring.
- **OpenGL / GLES (`src/renderer_gl.{h,cpp}`, `src/glcontext_egl.cpp`, `src/glimports.h`):** Shadow state cache and FBO elision, Direct State Access (`ARB_direct_state_access`), 3-slot persistent coherent mapped buffer ring (`ARB/EXT_buffer_storage` + `GLsync`), per-program shadow uniform cache, parallel shader compile, tightened `FrameBufferGL::discard`, `EGL_{KHR,EXT}_swap_buffers_with_damage`, `GL_ARB_texture_barrier` / framebuffer fetch capability reporting, and runtime `glGet` probing for `ARB_buffer_storage`, `ARB_clip_control`, and `ARB_direct_state_access` (no false positives on OpenGL 3.3–4.4 drivers).
- **Metal & D3D12 (`src/renderer_mtl.cpp`, `src/renderer_d3d12.cpp`):** Parity hooks for Reflet capabilities and barrier paths, Metal PSO `BGFX_STATE_LOCAL_READ_BARRIER` masking, and opt-in `BGFX_CONFIG_MTL_SET_BYTES` inline uniform submission (`<= 4096 B`).
- **Hardware Video (`src/video*.{h,cpp}`):** Per-codec gates (`H264`, `H265`, `VP9`, `AV1`) across Vulkan Video, MediaCodec, VideoToolbox/Metal, D3D11, and D3D12.

## `shaderc` Extensions (`tools/shaderc/`)

- **`kUniformInputAttachmentBit` (`0x08`):** Shader binary sampler flag for native input attachments.
- **`kUniformBindlessBit` (`0x40`):** Aliases `kUniformReadOnlyBit` for Set 1 bindless texture samplers (`OpTypeRuntimeArray`, `FixBindlessAndNonUniformTraverser` in `shaderc_spirv.cpp`).
- **`kUniformPushConstantBit` (`0x80`):** Aliases `kUniformCompareBit` for non-sampler `[[vk::push_constant]]` uniform blocks (`<= 128 B`).
- **SPIR-V (`shaderc_spirv.cpp`):** Empty `cbuffer UniformBlock {}` elision, native `ivec4`/`uvec4`/`bvec4`, orphaned Set-0 `separate_samplers` retention after `spirv-opt`, and `VK_EXT_descriptor_indexing` fixups.
- **GLSL (`shaderc_glsl.cpp`) & Metal (`shaderc_metal.cpp`):** Preserves `GL_{EXT,ARM}_shader_framebuffer_fetch` + `subpass_inputs`; supports ESSL 300+ native framebuffer fetch (`bgfx_LastFragColor` lowered via opaque `bgfx_LastFragColor_in` so full `spvtools::Optimizer` performance passes always run, then rewritten to `#extension GL_EXT_shader_framebuffer_fetch : require` + `inout` color output with zero phantom uniforms); enables `use_framebuffer_fetch_subpasses = true` on Metal; supports `flat uint/int/uvec*/ivec*` varyings (`shaderc.cpp`).

## Verification

Verified on Linux (`AMD Radeon RX 5700 XT`, Mesa `26.3.2`, Vulkan `1.4.363` + OpenGL `4.6`):
- `forma` release `ctest`: `27/27` PASS (`7.67 s`), including `BindlessSpriteBatchGpuTest`, `BindlessTextBatchGpuTest`, `LocalReadGpuTest`, `WindowManagerPartialRedrawTest`, and `CupertinoVulkanTest`.
- `gl-w5` (OpenGL 4.6): `160/160` graphics + `66/66` VFX visual tests PASS.
- `vk-async-w5` (`REFLET_BGFX_VK_ASYNC_TRANSFER=ON`): `160/160` graphics tests PASS.
- `stack12` GPU p50: `285.72 µs` (DCC preserved); `overlay_direct_modern`: `51.00 µs`; Dashboard Vulkan: `5591.8 FPS` (`gpu_p50 = 91.0 µs`, Max RSS `81.5 MiB`).

## Consuming This Fork

Pinned by [WeekAhrin/bgfx.cmake](https://github.com/WeekAhrin/bgfx.cmake) (branch `reflet`) and consumed with zero patches by `reflet` and `reflet-buildtools`.

# meshdraco
This filter decompresses the geometry of glTF models stored with Draco (KHR_draco_mesh_compression). meshgltf reads the model, sends it here when it needs to, and takes it back to draw it with mesh3d.

Name the three filters: `with="meshgltf_1;meshdraco_1;mesh3d_1"`. [meshgltf](https://github.com/Bevara/meshgltf)
opens the file; a model that uses `KHR_draco_mesh_compression` goes through this filter
and comes back with its geometry decompressed (see `gltf_parts.h`), then
[mesh3d](https://github.com/Bevara/mesh3d) draws it. A model that is not compressed
does not need this filter.

[Draco](https://github.com/google/draco) decompresses the geometry. It is by Google. Licence: Apache 2.0. Only its decoder of meshes is built.

## Requirements

[CMake](https://cmake.org/) is used as a build system. To install it, follow
[Debian build instructions](developing_in_debian.md).

[Emscripten SDK](https://emscripten.org/) is required for building
WebAssembly artifacts. To install it, follow the
[Download and Install](https://emscripten.org/docs/getting_started/downloads.html)
guide:

```bash
cd $OPT

# Get the emsdk repo.
git clone https://github.com/emscripten-core/emsdk.git

# Enter that directory.
cd emsdk

# Download and install the latest SDK tools.
./emsdk install latest

# Make the "latest" SDK "active" for the current user. (writes ~/.emscripten file)
./emsdk activate latest
```

## Building the accessor

```bash
# Setup EMSDK and other environment variables. In practice EMSDK is set to be
# $OPT/emsdk.
source $OPT/emsdk/emsdk_env.sh

# Assuming you are in the root level of the cloned repo :
emcmake cmake .
emmake make
```

Once built, you can use and distribute meshdraco_1.wasm with your universal tags.

## Documentation

For more details, please visit our documentation at https://bevara.com/documentation/develop/.

#
# Module: CelestialEngine/Engine/ThirdParty/Ktx
# File: CMakeLists.txt
# Created by: Catalin Chirosca
# Created: 2026-12-08
# Updated by: Catalin Chirosca
# Updated: 2026-12-09
#

cmake_minimum_required(VERSION 4.1)

# libktx: the Khronos library that reads and writes KTX 2.0, the container for textures the GPU can use as they are
# (any VkFormat, the whole mip chain, block-compressed formats). A static library, like glslang, so it ends up inside
# the one executable that links it
find_package(Ktx CONFIG REQUIRED)

add_library(CE_Vendor_Ktx INTERFACE)

set_target_properties(CE_Vendor_Ktx PROPERTIES
	LINKER_LANGUAGE CXX
)

target_link_libraries(CE_Vendor_Ktx INTERFACE
	CE_Config
	KTX::ktx
)

# Baking textures belongs to the build: only the texture compiler may link it. The engine reads the files it writes
# with a reader of its own (Core::BakedTexture), which needs a few hundred lines, not the whole library and its encoders
ce_restrict_link(CE_Vendor_Ktx ALLOWED CE_TextureCompiler CE_Core)

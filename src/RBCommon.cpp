//
// Created by rottenbamboo on 2023/5/27.
//

#include "RBCommon.h"

std::unordered_map<int, std::string> model_paths;

const std::string META_EXTENSION = ".meta";
const std::string MAT_EXTENSION = ".mat";
const std::string SCENE_EXTENSION = ".scene";
const std::string PREFAB_EXTENSION = ".prefab";
const std::string SHADER_EXTENSION = ".shader";

const std::string MODEL_PATH = GET_RESOURCE_ROOT_DIR + "models/mach.gltf";

const std::string TERRAIN_PATH = GET_RESOURCE_ROOT_DIR + "models/CraterCityMesh.fbx";

const std::string SAMURI_PATH = GET_RESOURCE_ROOT_DIR + "models/samuri.gltf";

const std::string TANK_PATH = GET_RESOURCE_ROOT_DIR + "models/tank.gltf";

const std::string LOW_POLY_TERRAIN_PATH = GET_RESOURCE_ROOT_DIR + "models/low_poly_terrain.gltf";

const TexturesInfo fallBackFormat{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, ""};

const std::string cachePath = GET_RESOURCE_ROOT_DIR + "Cache/AssetsRegistry.bin";

const std::string shaderDefinitionFilePath = "shaderDefinition/";
const std::string materialsFilePath = "materials/";
const std::string defaultMaterialPath = "default/default.mat";
const std::string sceneFilePath = "scenes/";
const std::string defaultSceneName = "untitled";
const std::string defaultFilePath = "default/";
const std::string defaultScenePath = "untitled.scene";
const std::string defaultWhiteImagePath = "textures/default_white.png";
const std::string SKY_SHADER_PATH = "shaderDefinition/skyDefinition.shader";
const std::string LIGHTING_SHADER_PATH = "shaderDefinition/lightingDefinition.shader";
const std::string POST_PROCESS_SHADER_PATH = "shaderDefinition/postProcessDefinition.shader";
const std::string BLOOM_BLUR_SHADER_PATH = "shaderDefinition/bloomBlurDefinition.shader";
const std::string BLOOM_SHADER_PATH = "shaderDefinition/bloomDefinition.shader";
const std::string DEFAULT_SHADER_REFLECTION = "shader/bin/gBufferFrag.spv";

const std::vector<TexturesInfo> inputImageInfoMech = 
{
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Substance_texture_baseColor.jpeg"},
    TexturesInfo{VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Substance_texture_normal.jpeg"},
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Substance_texture_metallicRoughness.png"},
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_Emission.jpeg"}
};

const std::vector<TexturesInfo> inputImageInfoLighting = 
{
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_BaseMap.jpg"}, // BaseMap
    TexturesInfo{VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_Normal.jpg"}, // Normal
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_AO.jpeg"}, // AO
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_Emission.jpeg"},  // Emission
    TexturesInfo{VK_FORMAT_D32_SFLOAT, VK_IMAGE_ASPECT_DEPTH_BIT, false, "textures/Mech_Emission.jpeg"}  // Depth
};

const std::vector<TexturesInfo> postProcessTexDescArray = 
{
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_BaseMap.jpg"} // BaseMap
};

const std::vector<TexturesInfo> bloomTexDescArray = 
{
    TexturesInfo{VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT, false, "textures/Mech_BaseMap.jpg"} // BaseMap
};

const TextureParams attachmentParams
{
    attachmentUsageFlagBits,
    VK_IMAGE_ASPECT_COLOR_BIT,
    VK_FORMAT_R8G8B8A8_UNORM,
    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
};

const TextureParams depthParams
{
    VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
    VK_IMAGE_ASPECT_DEPTH_BIT,
    VK_FORMAT_D32_SFLOAT,
    VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
};

const std::vector<TexturesInfo> inputImageInfoSkyBox = {
    TexturesInfo{VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_ASPECT_COLOR_BIT, true, "textures/cape_hill_4k.hdr"}
};

uint32_t mipLevels;

VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_1_BIT;
VkSampleCountFlagBits msaaSamples2 = VK_SAMPLE_COUNT_2_BIT;
VkSampleCountFlagBits msaaSamples4 = VK_SAMPLE_COUNT_4_BIT;
VkExtent2D swapChainExtent;
uint32_t currentFrame = 0;

bool checkbox = false;
bool isDeviceSupportHDR = false;
bool isDesiredHDR = true;

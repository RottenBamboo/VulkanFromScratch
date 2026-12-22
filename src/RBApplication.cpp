//
// Created by rottenbamboo on 2023/5/16.
//

#include "RBApplication.h"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <thread>

#include "json.h"
#include <fstream>
#include <string>
namespace fs = std::filesystem;

namespace RottenBamboo {

        RBApplication* RBApplication::instance = nullptr;
        RBGUI* RBApplication::ptr_gui = nullptr;
        RBResourceShader* RBApplication::ptr_resourceShader = nullptr;
        std::unordered_map<uuids::uuid, RBShaderDefinition>* RBApplication::ptr_shaderDefinition = nullptr;
        std::vector<RBDescriptors*>* RBApplication::ptr_Descriptors = nullptr;
        std::vector<RBDescriptors*> RBApplication::updatedDescriptors{};
        bool RBApplication::descriptorSetsUpdate = false;
        std::vector<ImageResourcePtr> RBApplication::oldImageResourceVec;
        RBAssetsRegistry* RBApplication::ptr_assetsRegistry = new RBAssetsRegistry();
        ResourceManager* RBApplication::ptr_resourceManager = nullptr;
        RBSimplePrimitive* RBApplication::ptr_simplePrimitive = nullptr;
        RBScene* RBApplication::ptr_scene = nullptr;
        
        RBScene* RBApplication::GetScene()
        {
            return RBApplication::ptr_scene;
        }
        
        RBSimplePrimitive* RBApplication::GetSimplePrimitive()
        {
            return RBApplication::ptr_simplePrimitive;
        }

        ResourceManager* RBApplication::GetResourceManager()
        {
            return RBApplication::ptr_resourceManager;
        }

        RBAssetsRegistry* RBApplication::GetAssetRegistry()
        {
            return RBApplication::ptr_assetsRegistry;
        }
        
        RBGUI* RBApplication::GetGUI() 
        {
            return RBApplication::ptr_gui;
        }

        RBResourceShader* RBApplication::GetResourceShader() 
        {
            return RBApplication::ptr_resourceShader;
        }

        std::unordered_map<uuids::uuid, RBShaderDefinition>* RBApplication::GetShaderDefinition() 
        {
            return RBApplication::ptr_shaderDefinition;
        }
        RBShaderDefinition* RBApplication::GetShaderDefinition(const uuids::uuid& guid) 
        {
            auto it = ptr_shaderDefinition->find(guid);
            return it != ptr_shaderDefinition->end() ? &ptr_shaderDefinition->at(guid) : nullptr;
        }
        std::vector<RBDescriptors*>* RBApplication::GetDescriptors()
        {
            return RBApplication::ptr_Descriptors;
        }

        std::vector<RBDescriptors*>* RBApplication::GetUpdatedDescriptors()
        {
            return &RBApplication::updatedDescriptors;
        }
        
        std::vector<ImageResourcePtr>* RBApplication::GetOldImageResource()
        {
            return &oldImageResourceVec;
        }

        RBApplication::RBApplication() 
        {

        instance = this;
        InitializeFileListener();
        lastFrameTime = std::chrono::high_resolution_clock::now();
        cameraManager = std::make_unique<RBRuntimeCameraManager>();
        InitializeWindow();
        InitializeCamera();
        InitializeDevice();
        InitializeCommandBuffer();
        RBApplication::ptr_assetsRegistry = &assetsRegistry;
        ptr_shaderDefinition = &shaderDefinitions;
        ptr_simplePrimitive = &m_simplePrimitive;
        ptr_resourceShader = &resourceShader;
        ptr_Descriptors = &m_pDescriptorsGBuffersVec;
        ptr_gui = &gui;

        std::string rootPath = GET_PROJECT_ROOT_DIR + "resource";
        assetsRegistry.Initialize(rootPath, cachePath);

        model_paths.insert({0, MODEL_PATH});
        model_paths.insert({1, SAMURI_PATH});
        model_paths.insert({2, TANK_PATH});

        ptr_resourceManager = &resourceManager;

        InitializeShaderDefinition();
        for(auto it = GetShaderDefinition()->begin(); it != GetShaderDefinition()->end(); it++)
        {
            RBShaderDefinition& rbShaderDef = shaderDefinitions[it->first];
            RBShaderDefinitionData* definitionData = &rbShaderDef.GetData();
            std::string pathShader;

            for(auto itt : definitionData->stages)
            {
                pathShader = itt.path;

                auto guid = GetAssetRegistry()->GetGuid(pathShader);
                resourceShader.Load(guid.value());
                resourceShader.Reflect(pathShader, guid.value(), *resourceShader.Get(guid.value()));
            }
        }

        InitializeBuffers();
        
        InitializeMaterial();

        //InitializeScene();
        LoadDefaultScene();

        updatedDescriptors.clear();
        updatedDescriptors.reserve(0);
        InitializeDescriptors();

        InitializeSwapChain();
        InitializeGraphicPipeline();
        InitializeStaticPtr();

        InitializeGUI();
        InitializeMatrix();
        InitializeEditorMaterial();
        
        std::cout << "RBApplication::RBApplication()" << std::endl;
            RBLOG_INFO("RBApplication::RBApplication()");
    }
    void RBApplication::InitializeEditorMaterial()
    {
        editorMaterial.Load(materialsFilePath + "0mech_material" + MAT_EXTENSION);
        RBLOG_INFO("RBApplication::InitializeEditorMaterial()");
    }
    void RBApplication::InitializeMaterial()
    {
        RBLOG_INFO("Resource root: %s, cwd: %s",
           GET_RESOURCE_ROOT_DIR.c_str(),
           std::filesystem::current_path().string().c_str());
        RBMaterial materialLoadItem{"", device, commandBuffer};
        auto count = std::distance(fs::directory_iterator(GET_RESOURCE_ROOT_DIR + materialsFilePath), fs::directory_iterator{});
        initializedMaterialsVec.clear();
        initializedMaterialsVec.reserve(count);
        int offset = 0;
        for (const auto& entry : fs::directory_iterator(GET_RESOURCE_ROOT_DIR + materialsFilePath))
        {
            if (entry.is_regular_file() && entry.path().extension() == MAT_EXTENSION)
            {
                std::string relativePath = fs::relative(entry.path(), GET_RESOURCE_ROOT_DIR).string();
                relativePath = NormalizePathString(relativePath);
                materialLoadItem.Load(relativePath);
                materialLoadItem.SetDescriptorOffset(offset);
                offset++;
                initializedMaterialsVec.push_back(materialLoadItem);
            }
        }

        RBLOG_INFO("RBApplication::InitializeMaterial()");
    }

    std::shared_ptr<RBMaterial> RBApplication::AddMaterial(const std::string& materialPath)
    {
        std::string path = materialPath;
        if (materialPath.empty()) 
        {
            path = defaultMaterialPath;
        }
        ResourceManager* resourceManager = RBApplication::GetResourceManager();
        std::shared_ptr<RBMaterial> material = resourceManager->Load<RBMaterial>(path);
        appendMaterialsVec.push_back(*material);
        uuids::uuid guidVertex;
        uuids::uuid guidFragment;
        CreateNewDescriptors(appendMaterialsVec, guidVertex, guidFragment);
        material->SetDescriptorOffset(appendMaterialsVec.back().GetDescriptorOffset());
        appendMaterialsVec.clear();
        return material;
    }

    void RBApplication::InitializeShaderDefinition()
    {
        int shaderDefSize = GetShaderDefinition()->size();
        for(auto it = GetShaderDefinition()->begin(); it != GetShaderDefinition()->end(); it++)
        {
            RBShaderDefinition shaderDef;
            std::string relativePath = GetAssetRegistry()->GetPath(it->first).value();
            shaderDef.Load(relativePath);
            it->second = shaderDef;
        }
    }
    void RBApplication::InitializeStaticPtr()
    {
    }

    RBApplication::~RBApplication() 
    {
        GetAssetRegistry()->SaveCache(cachePath);
        initializedMaterialsVec.clear();
        appendMaterialsVec.clear();
        ptr_assetsRegistry = nullptr;

        instance = nullptr;
        ptr_gui = nullptr;
        ptr_resourceShader = nullptr;
        ptr_shaderDefinition = nullptr;
        ptr_Descriptors = nullptr;
        descriptorSetsUpdate = false;
        ptr_resourceManager = nullptr;
        ptr_simplePrimitive = nullptr;
        ptr_scene = nullptr;
    }

    void RBApplication::InitializeWindow()
    {
        windows.InitializeWindow();
        std::cout << "RBApplication::InitializeWindow()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeWindow()");
    }

    void RBApplication::InitializeCamera()
    {
        windows.SetEventCallback([this](const SDL_Event& e) {
            if (cameraManager) {
                cameraManager->OnEvent(e);
            }
        });
        std::cout << "RBApplication::InitializeCamera()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeCamera()");
    }
    void RBApplication::InitializeDevice()
    {
        device.InitializeDevice();
        std::cout << "RBApplication::InitializeDevice()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeDevice()");
    }
    void RBApplication::InitializeCommandBuffer()
    {
        commandBuffer.InitializeCommandBuffer();
        std::cout << "RBApplication::InitializeCommandBuffer()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeCommandBuffer()");
    }

    void RBApplication::InitializeSwapChain()
    {
        swapChain.SetDepthView(&(descriptorsAttachment.rbImageManager.imageBundles[descriptorsAttachment.rbImageManager.getImageCount() - 1].imageView));
        swapChain.InitializeSwapChain();
        std::cout << "RBApplication::InitializeSwapChain()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeSwapChain()");
    }

    void RBApplication::InitializeFileListener()
    {
        m_FileListener = std::make_unique<RBAssetsRegistryListener>(m_FileEventQueue, m_EventMutex);
        m_FileWatcher = std::make_unique<efsw::FileWatcher>();
        
        std::string watchPath = fs::absolute(GET_RESOURCE_ROOT_DIR).string();
        m_FileWatcher->addWatch(watchPath, m_FileListener.get(), true);
        m_FileWatcher->watch();
    
    RBLOG_INFO("File watcher started on: " + watchPath);
    }

    void RBApplication::InitializeBuffers()
    {
        for(int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            uniformBuffers1[i].CreateBufferNoStageing();
        }

            std::cout << "RBApplication::InitializeBuffers()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeBuffers()");
    }

    void RBApplication::CreateNewDescriptors(std::vector<RBMaterial>& materials, uuids::uuid& guidVertex, uuids::uuid& guidFragment)
    {
        int descriptorIndex = m_descriptorsGBuffersVec.size();
        int materialIndex = 0;
       for(auto& item : materials)
        {
            int descriptorsCount = item.GetData().shaderReflection.descriptorSets.size();
            if(descriptorsCount > 0)
            {
                for(const auto& imageDesc : item.GetData().shaderReflection.descriptorSets)
                {
                    //get image texture
                    int imageCount = imageDesc.second.bindings.size();
                    if(imageDesc.second.bindings.size() > 0)
                    {
                        std::vector<TexturesInfo> texturesInfo;
                        texturesInfo.reserve(imageCount);
                        for(int i = 0; i < imageDesc.second.bindings.size(); i++)
                        {
                            TexturesInfo info;
                            RBShaderParamType type;
                            RBShaderTextureType textureType;
                            if(imageDesc.second.bindings.find(i + 1) == imageDesc.second.bindings.end())
                            {
                                continue;
                            }
                            const RBDescriptorBinding& imageBindings = imageDesc.second.bindings.find(i + 1)->second;
                            if(imageBindings.type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER || imageBindings.type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)
                            {
                                //check shaderDefinitiona map type.
                                type = item.GetData().shaderDefinition.GetData().parameters[i].type;
                                textureType = item.GetData().shaderDefinition.GetData().parameters[i].textureType;
                                if(type == RBShaderParamType::Texture2D)
                                {
                                    info.path = imageBindings.texturePath;
                                    switch(textureType)
                                    {
                                        case RBShaderTextureType::Albedo:
                                        {
                                            info.format = VK_FORMAT_R8G8B8A8_SRGB;
                                            info.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
                                            info.isHDR = false;
			                                break;
                                        }
                                        case RBShaderTextureType::Normal:
                                        {
                                            info.format = VK_FORMAT_R8G8B8A8_UNORM;
                                            info.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
                                            info.isHDR = false;
			                                break;
                                        }
                                        case RBShaderTextureType::MRAE:
                                        {
                                            info.format = VK_FORMAT_R8G8B8A8_UNORM;
                                            info.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
                                            info.isHDR = false;
			                                break;
                                        }
                                        case RBShaderTextureType::Position:
                                        {
                                            info.format = VK_FORMAT_R16G16B16A16_SFLOAT;
                                            info.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
                                            info.isHDR = false;
			                                break;
                                        }
                                        default:
                                        {
                                            info.format = VK_FORMAT_R8G8B8A8_UNORM;
                                            info.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
                                            info.isHDR = false;
			                                break;
                                        }
                                    }
                                }
                            }
                            texturesInfo.push_back(info);
                        }
                        auto descriptor = std::make_unique<RBDescriptors>(device, commandBuffer);
                        descriptor->SetResourcesInfos(texturesInfo, false, uniformBuffers1, (descriptorIndex + materialIndex) * UNIFORM_BUFFER_SHADER_VARIABLES_SIZE, UNIFORM_BUFFER_SHADER_VARIABLES_SIZE);
                        m_descriptorsGBuffersVec.push_back(std::move(descriptor));
                    }
                }
            }
            item.SetDescriptorOffset(descriptorIndex + materialIndex);
            materialIndex++;
        }
        
        m_pDescriptorsGBuffersVec.reserve(m_descriptorsGBuffersVec.size());
        
        int materialCount = materials.size();
        std::string pathShader;
        for(int index = descriptorIndex; index < descriptorIndex + materialCount; index++)
        {
            materialIndex = index - descriptorIndex;
            RBShaderDefinition* shaderDef = GetShaderDefinition(materials[materialIndex].GetData().shaderDefinitionGuid);
            for(int i = 0; i < shaderDef->GetData().stages.size(); i++)
            {
                pathShader = shaderDef->GetData().stages[i].path;
                
                switch(shaderDef->GetData().stages[i].stage)
                {
                    case RBShaderStageKind::Vertex:
                        guidVertex = GetAssetRegistry()->GetGuid(pathShader).value();
                        break;
                    case RBShaderStageKind::Fragment:
                        guidFragment = GetAssetRegistry()->GetGuid(pathShader).value();
                        break;
                    default:
                        break;
                }
            }
            m_descriptorsGBuffersVec[index].get()->InitializeDescriptors(resourceShader.GetReflection(guidVertex), resourceShader.GetReflection(guidFragment));
            m_pDescriptorsGBuffersVec.push_back(m_descriptorsGBuffersVec[index].get());
        } 
    }
    
    void RBApplication::InitializeDescriptors()
    {

        RBSwapChain::SetSwapChainExtent(device, windows);
        m_descriptorsGBuffersVec.reserve(initializedMaterialsVec.size());
        //GBuffer pass descriptors
        uuids::uuid guidVertex;
        uuids::uuid guidFragment;
        CreateNewDescriptors(initializedMaterialsVec, guidVertex, guidFragment);

        //initializedMaterialsVec.clear();
        
        descriptorsGBuffer.InitializeDescriptors(resourceShader.GetReflection(guidVertex), resourceShader.GetReflection(guidFragment));
        
        //sky pass descriptors
        auto skyShaderGuid = GetAssetRegistry()->GetGuid(SKY_SHADER_PATH);
        RBShaderDefinition* shaderDefSky = GetShaderDefinition(skyShaderGuid.value());
        std::string pathShaderVertex = shaderDefSky->GetData().stages[0].path;
        guidVertex = GetAssetRegistry()->GetGuid(pathShaderVertex).value();
        std::string pathShaderFragment = shaderDefSky->GetData().stages[1].path;
        guidFragment = GetAssetRegistry()->GetGuid(pathShaderFragment).value();
        descriptorsSkyBox.InitializeDescriptors(resourceShader.GetReflection(guidVertex), resourceShader.GetReflection(guidFragment));

        //lighting pass
        auto lightingShaderGuid = GetAssetRegistry()->GetGuid(LIGHTING_SHADER_PATH);
        RBShaderDefinition* shaderDefLighting = GetShaderDefinition(lightingShaderGuid.value());
        pathShaderVertex = shaderDefLighting->GetData().stages[0].path;
        guidVertex = GetAssetRegistry()->GetGuid(pathShaderVertex).value();
        pathShaderFragment = shaderDefLighting->GetData().stages[1].path;
        guidFragment = GetAssetRegistry()->GetGuid(pathShaderFragment).value();
        descriptorsLighting.InitializeDescriptors(resourceShader.GetReflection(guidVertex), resourceShader.GetReflection(guidFragment), true);

        //save attachment
        descriptorsAttachment.InitializeDescriptorsFrameBuffer(swapChainExtent, attachmentParams, depthParams, resourceShader.GetReflection(guidVertex), resourceShader.GetReflection(guidFragment), true);

        //post process pass
        auto postProcessShaderGuid = GetAssetRegistry()->GetGuid(POST_PROCESS_SHADER_PATH);
        RBShaderDefinition* shaderDefPostProcess = GetShaderDefinition(postProcessShaderGuid.value());
        pathShaderVertex = shaderDefPostProcess->GetData().stages[0].path;
        guidVertex = GetAssetRegistry()->GetGuid(pathShaderVertex).value();
        pathShaderFragment = shaderDefPostProcess->GetData().stages[1].path;
        guidFragment = GetAssetRegistry()->GetGuid(pathShaderFragment).value();
        auto postProcessGuidVertex = guidVertex;
        auto postProcessGuidFragment = guidFragment;
        TextureParams postProcessAttachmentParams = attachmentParams;

        postProcessAttachmentParams.format = chooseSwapSurfaceFormat(querySwapChainSupport(device.physicalDevice, device.surface).formats).format;

        //swapchain frame buffer for post process pass
        descriptorsPostProcess.InitializeDescriptorsFrameBuffer(swapChainExtent, postProcessAttachmentParams, depthParams, resourceShader.GetReflection(postProcessGuidVertex), resourceShader.GetReflection(postProcessGuidFragment), false);
        
        //bloom prefilter pass
        auto bloomShaderGuid = GetAssetRegistry()->GetGuid(BLOOM_SHADER_PATH);
        RBShaderDefinition* shaderDefBloom = GetShaderDefinition(bloomShaderGuid.value());
        pathShaderVertex = shaderDefBloom->GetData().stages[0].path;
        guidVertex = GetAssetRegistry()->GetGuid(pathShaderVertex).value();
        pathShaderFragment = shaderDefBloom->GetData().stages[1].path;
        guidFragment = GetAssetRegistry()->GetGuid(pathShaderFragment).value();
        auto bloomPrefilterGuidVertex = guidVertex;
        auto bloomPrefilterGuidFragment = guidFragment;
        descriptorsBloomPrefilter.InitializeMiddleDescriptors(descriptorsPostProcess, swapChainExtent, msaaSamples, resourceShader.GetReflection(bloomPrefilterGuidVertex), resourceShader.GetReflection(bloomPrefilterGuidFragment), false);
        
        //bloom blur pass
        auto bloomBlurShaderGuid = GetAssetRegistry()->GetGuid(BLOOM_BLUR_SHADER_PATH);
        RBShaderDefinition* shaderDefBloomBlur = GetShaderDefinition(bloomBlurShaderGuid.value());
        pathShaderVertex = shaderDefBloomBlur->GetData().stages[0].path;
        guidVertex = GetAssetRegistry()->GetGuid(pathShaderVertex).value();
        pathShaderFragment = shaderDefBloomBlur->GetData().stages[1].path;
        guidFragment = GetAssetRegistry()->GetGuid(pathShaderFragment).value();
        auto bloomBlurGuidVertex = guidVertex;
        auto bloomBlurGuidFragment = guidFragment;
        descriptorsBloomBlur.InitializeMiddleDescriptors(descriptorsPostProcess, swapChainExtent, msaaSamples, resourceShader.GetReflection(bloomBlurGuidVertex), resourceShader.GetReflection(bloomBlurGuidFragment), false, 5);

        std::cout << "RBApplication::InitializeDescriptors(const RBResourceShader& resourceShader)" << std::endl;
            RBLOG_INFO("RBApplication::InitializeDescriptors(const RBResourceShader& resourceShader)");
    }

    void RBApplication::InitializeGraphicPipeline()
    {
        gBufferPass.InitializeGraphicPipeline();

        lightPassManager.InitializeGraphicPipeline();

        postProcessManager.InitializeGraphicPipeline();

        skyPassManager.InitializeGraphicPipeline();
        std::cout << "RBApplication::InitializeGraphicPipeline()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeGraphicPipeline()");
    };

    void RBApplication::InitializeGUI()
    {
        gui.SetResourceManager(&resourceManager);
        gui.Initialize(swapChain.renderPass);
        gui.SetEditorMaterial(&editorMaterial);
        std::cout << "RBApplication::InitializeGUI()" << std::endl;
            RBLOG_INFO("RBApplication::InitializeGUI()");
    };

    void RBApplication::LoadDefaultScene()
    {
        RBScene newScene(defaultScenePath);
        newScene.SetDefault(true);
        newScene.Load(defaultScenePath);
        newScene.SetDefault(false);
        RBApplication::instance->scene = std::move(newScene);
        RBApplication::ptr_scene = &RBApplication::instance->scene;
    }
    void RBApplication::InitializeScene()
    {
        scene.SetRoot(std::make_unique<RBSceneNode>("untitled", nullptr, uuids::uuid()));
        ptr_scene = &scene;
        RBSceneNode* root = ptr_scene->GetRoot();
        for(int i = 0; i < model_paths.size(); ++i)
        {
            std::string count = std::to_string(resourceManager.Count<RBModel>());
            auto res = resourceManager.Load<RBModel>(model_paths[i]);
            std::string modelPath = NormalizePathString(model_paths[i]);
            modelPath = NormalizePathString(fs::relative(modelPath, GET_RESOURCE_ROOT_DIR).string());
            RBSceneNode* node = root->CreateChild(modelPath + count);

            vector3 pos(0, 0, 0);
            vector3 scale(1, 1, 1);
            quat rot(1, 0, 0, 0);
            if (node)
            {
                node->m_Resource = res.get();
                node->m_Model = res;
                node->m_Material = std::make_shared<RBMaterial>(appendMaterialsVec[i]);
                node->m_Transform = Transform(pos, scale, rot);
                node->SetDescriptorOffset(node->m_Material->GetDescriptorOffset());
            }
        }
    }

    void RBApplication::transformModelVertex(
    aiMesh* meshPtr, 
    std::vector<Vertex>& vertexBuffer, 
    int& vertexWriteIndex, 
    const aiMatrix4x4& transform)
{
    aiMatrix3x3 normalMatrix = aiMatrix3x3(transform);
    normalMatrix.Inverse().Transpose();

    for (unsigned int v = 0; v < meshPtr->mNumVertices; ++v) 
    {
        aiVector3D vertex = meshPtr->mVertices[v];
        vertex *= transform;  //transform the vertex position

        vertexBuffer[vertexWriteIndex].pos = { vertex.x, vertex.y, vertex.z };
        vertexBuffer[vertexWriteIndex].color = {1.0f, 1.0f, 1.0f};

        if (meshPtr->HasTangentsAndBitangents()) 
        {
            aiVector3D tangent = meshPtr->mTangents[v];
            tangent = normalMatrix * tangent;
            vertexBuffer[vertexWriteIndex].tangent = glm::vec3(tangent.x, tangent.y, tangent.z);
        }
        else 
        {
            vertexBuffer[vertexWriteIndex].tangent = {0.0f, 0.0f, 0.0f};
        }

        if (meshPtr->HasNormals()) 
        {
            aiVector3D normal = meshPtr->mNormals[v];
            normal = normalMatrix * normal;
            vertexBuffer[vertexWriteIndex].normal = glm::vec3(normal.x, normal.y, normal.z);
        }
        else 
        {
            vertexBuffer[vertexWriteIndex].normal = {0.0f, 0.0f, 0.0f};
        }
        
        if (meshPtr->HasTextureCoords(0)) 
        {
            vertexBuffer[vertexWriteIndex].texCoord = 
            {
                meshPtr->mTextureCoords[0][v].x,
                meshPtr->mTextureCoords[0][v].y
            };
        } 
        else 
        {
            vertexBuffer[vertexWriteIndex].texCoord = {0.0f, 0.0f};
        }

        vertexWriteIndex++;
    }
}

void RBApplication::processModelNode(
    const aiNode* node,
    const aiScene* scene,
    std::vector<Vertex>& vertexBuffer,
    std::vector<uint32_t>& indexBuffer,
    int& vertexWriteIndex,
    int& vertexStartOffset,
    const aiMatrix4x4& parentTransform)
    {
        aiMatrix4x4 currentTransform = parentTransform * node->mTransformation;

        for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        {
            aiMesh* meshPtr = scene->mMeshes[node->mMeshes[i]];

            // vertex push back
            transformModelVertex(meshPtr, vertexBuffer, vertexWriteIndex, currentTransform);

            // index push back
            for (unsigned int f = 0; f < meshPtr->mNumFaces; ++f) 
            {
                aiFace& face = meshPtr->mFaces[f];
                if (face.mNumIndices != 3) continue;

                for (unsigned int idx = 0; idx < 3; ++idx) 
                {
                    indexBuffer.push_back(face.mIndices[idx] + vertexStartOffset);
                }
            }

            vertexStartOffset += meshPtr->mNumVertices;
        }

        //recursively process children nodes
        for (unsigned int c = 0; c < node->mNumChildren; ++c)
        {
            processModelNode(node->mChildren[c], scene, vertexBuffer, indexBuffer, vertexWriteIndex, vertexStartOffset, currentTransform);
        }
    }

    void RBApplication::UpdateSceneTransform(RBSceneNode* root, vector3 pos = vector3(0, 0, 0), vector3 scale = vector3(1, 1, 1), quat rot = quat(1, 0, 0, 0))
    {
        if(root != nullptr)
        {
            Transform transform(pos, scale, rot);
            root->SetTransform(transform);
        }
        for (size_t i = 0; i < root->GetChildCount(); ++i) 
        {
            RBSceneNode* child = root->GetChild(i);
            UpdateSceneTransform(child);
        }
    }

    void RBApplication::CopySceneTransform(RBSceneNode* root, int frameIndex, UniformBufferShaderVariables* uniformShaderVariables)
    {
        int offset = 0;
        if(root->m_Material)
        {
            offset = root->GetDescriptorOffset();
        }
        UniformBufferShaderVariables* base = static_cast<UniformBufferShaderVariables*>(uniformBuffers1[frameIndex].bufferMapped);
        memcpy(base + offset, uniformShaderVariables, UNIFORM_BUFFER_SHADER_VARIABLES_SIZE);

        for (size_t i = 0; i < root->GetChildCount(); ++i) 
        {
            RBSceneNode* child = root->GetChild(i);
            uniformShaderVariables->model = child->m_Transform.GetModelMatrix();
            CopySceneTransform(child, frameIndex, uniformShaderVariables);
        }
    }

    void RBApplication::InitializeMatrix()
    {
        RBSceneNode *root = ptr_scene->GetRoot();
        UpdateSceneTransform(root);

        uniformShaderVariables.model = root->m_Transform.GetModelMatrix();
        uniformShaderVariables.view = mainCamera.GetViewMatrix();
        float aspectRatio = static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height);
        uniformShaderVariables.proj = mainCamera.GetProjectionMatrix(aspectRatio);
        uniformShaderVariables.screenSize = glm::vec4(swapChainExtent.width, swapChainExtent.height, 1.0f / swapChainExtent.width, 1.0f / swapChainExtent.height);
        uniformShaderVariables.cameraPos = mainCamera.position;
    }

    void RBApplication::updateUniformBuffer(uint32_t currentImage)
    {
        RBSceneNode *root = ptr_scene->GetRoot();

        uniformShaderVariables.view = mainCamera.GetViewMatrix();
        float aspectRatio = static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height);
        uniformShaderVariables.proj = mainCamera.GetProjectionMatrix(aspectRatio);
        uniformShaderVariables.screenSize = glm::vec4(swapChainExtent.width, swapChainExtent.height, 1.0f / swapChainExtent.width, 1.0f / swapChainExtent.height);
        uniformShaderVariables.cameraPos = mainCamera.position;

        if (root) 
        {
            uniformShaderVariables.model = root->GetTransform().GetModelMatrix();
            //copy uniform params per node
            CopySceneTransform(root, currentImage, &uniformShaderVariables);
        }
        
    }


    void RBApplication::run() {
        while (!windows.shouldClose()) {

            auto now = std::chrono::high_resolution_clock::now();
            float deltaTime = std::chrono::duration<float, std::chrono::seconds::period>(now - lastFrameTime).count();
            lastFrameTime = now;

            windows.PollEvents();

            auto currentTime = std::chrono::high_resolution_clock::now();
            if (cameraManager) {
                cameraManager->Update(mainCamera, deltaTime);
            }
            drawFrame();
        }
        vkDeviceWaitIdle(device.device);
    }
    void RBApplication::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
        //std::cout << "begin recordCommandBuffer" << std::endl;
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = 0;
        beginInfo.pInheritanceInfo = nullptr;
        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
            RBLOG_FATAL("failed to begin recording command buffer!");
            throw std::runtime_error("failed to begin recording command buffer!");
        }

        std::array<VkClearValue, TEXTURE_PATHS_MECH_GBUFFER_OUTPUT_COUNT> clearValues{};
        clearValues[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        clearValues[1].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        clearValues[2].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        clearValues[3].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        clearValues[4].depthStencil = {1.0f, 0};

        VkRenderPassBeginInfo gbufferRenderPassInfo{};
        gbufferRenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        gbufferRenderPassInfo.renderPass = gBufferPass.renderPass;
        gbufferRenderPassInfo.framebuffer = gBufferPass.gBufferFrameBuffers;
        gbufferRenderPassInfo.renderArea.offset = {0, 0};
        gbufferRenderPassInfo.renderArea.extent = swapChainExtent;
        gbufferRenderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        gbufferRenderPassInfo.pClearValues = clearValues.data();

        
         //std::cout << "before gBufferPass::Execute()" << std::endl;
        // gbuffer pass pipeline
        gBufferPass.Execute(commandBuffer, gbufferRenderPassInfo, m_pDescriptorsGBuffersVec, resourceManager);

        //std::cout << "after gBufferPass::Execute()" << std::endl;

        // VkBuffer lightingVertexBuffers[] = {mesh.vertexBuffer.buffer};
        // VkDeviceSize lightingOffsets[] = {0};

        // for (int i = 0; i < gBufferPass.rbColorAttachmentCount; ++i) {
        //     VkImageMemoryBarrier barrier{};
        //     barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        //     barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        //     barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        //     barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        //     barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        //     barrier.image = descriptorsAttachment.rbImageManager.imageBundles[i].image;
        //     barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        //     barrier.subresourceRange.baseMipLevel = 0;
        //     barrier.subresourceRange.levelCount = 1;
        //     barrier.subresourceRange.baseArrayLayer = 0;
        //     barrier.subresourceRange.layerCount = 1;
        
        //     barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        //     barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        
        //     vkCmdPipelineBarrier(
        //         commandBuffer,
        //         VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        //         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        //         0,
        //         0, nullptr,
        //         0, nullptr,
        //         1, &barrier
        //     );
        // }

        VkSampler gbufferSampler = gBufferPass.rbColorAttachmentDescriptors.rbImageManager.imageBundles[0].sampler;
        
        descriptorsLighting.descriptorSetManager.clearDescriptorWrites();

        {
            VkDescriptorBufferInfo bufferInfo{};
            bufferInfo.buffer = descriptorsLighting.rbBufferPtr[currentFrame].buffer;
            bufferInfo.offset = 0;
            bufferInfo.range = device.GetUniformBufferAlignedSize(sizeof(UniformBufferShaderVariables));

            descriptorsLighting.descriptorSetManager.fillDescriptotSetsWriteBuffer(currentFrame, 0, 0, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, &bufferInfo);

            //set gbuffer attachment output as lighting pass input
            for(int j = 0; j < gBufferPass.rbColorAttachmentDescriptors.rbImageManager.getImageCount(); j++)
            {
                descriptorsLighting.rbImageManager.imageBundles[j].imageInfo.imageLayout = attachmentParams.layout;
                descriptorsLighting.rbImageManager.imageBundles[j].imageInfo.imageView = gBufferPass.rbColorAttachmentDescriptors.rbImageManager.imageBundles[j].imageView;
                descriptorsLighting.rbImageManager.imageBundles[j].imageInfo.sampler = gBufferPass.rbColorAttachmentDescriptors.rbImageManager.imageBundles[j].sampler;
                descriptorsLighting.descriptorSetManager.fillDescriptotSetsWriteImage(currentFrame, j + 1, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &gBufferPass.rbColorAttachmentDescriptors.rbImageManager.imageBundles[j].imageInfo);
            }

            descriptorsLighting.descriptorSetManager.updateDescriptorSets(device);
        }

        
        // Sky pass: first render on the swap-chain image each frame — clears to black.
        VkRenderPassBeginInfo skyRenderPassInfo{};
        skyRenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        skyRenderPassInfo.renderPass = swapChain.renderPassSky;
        skyRenderPassInfo.framebuffer = swapChain.swapChainFrameBuffers[imageIndex];
        skyRenderPassInfo.renderArea.offset = {0, 0};
        skyRenderPassInfo.renderArea.extent = swapChainExtent;

        VkClearValue skyClearValue{};
        skyClearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        skyRenderPassInfo.clearValueCount = 1;
        skyRenderPassInfo.pClearValues = &skyClearValue;

        // Lighting pass: loads the sky output and composites the deferred lighting result.
        VkRenderPassBeginInfo lightingRenderPassInfo{};
        lightingRenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        lightingRenderPassInfo.renderPass = swapChain.renderPass;
        lightingRenderPassInfo.framebuffer = swapChain.swapChainFrameBuffers[imageIndex];
        lightingRenderPassInfo.renderArea.offset = {0, 0};
        lightingRenderPassInfo.renderArea.extent = swapChainExtent;

        VkClearValue lightingClearValue{};
        lightingClearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        lightingRenderPassInfo.clearValueCount = 1;
        lightingRenderPassInfo.pClearValues = &lightingClearValue;

        // Post process pass
        VkRenderPassBeginInfo postProcessRenderPassInfo{};
        postProcessRenderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        postProcessRenderPassInfo.renderPass = swapChain.renderPass;
        postProcessRenderPassInfo.framebuffer = swapChain.swapChainFrameBuffers[imageIndex];
        postProcessRenderPassInfo.renderArea.offset = {0, 0};
        postProcessRenderPassInfo.renderArea.extent = swapChainExtent;

        VkClearValue postProcessClearValue{};
        postProcessClearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        postProcessRenderPassInfo.clearValueCount = 1;
        postProcessRenderPassInfo.pClearValues = &postProcessClearValue;

        //skybox and lighting renderpass write into before post process frame buffer
        auto& postProcessInput = descriptorsPostProcess.rbImageManager.imageBundles[0];
        skyPassManager.Execute(commandBuffer, skyRenderPassInfo, descriptorsSkyBox,
                   postProcessInput.image, postProcessInput.imageView);

        lightPassManager.Execute(commandBuffer, lightingRenderPassInfo, descriptorsLighting, 
                         postProcessInput.image, postProcessInput.imageView, 
                         gui, uniformShaderVariables);

        postProcessManager.Execute(commandBuffer, postProcessRenderPassInfo, descriptorsPostProcess, 
                         swapChain.swapChainImages[imageIndex], swapChain.GetSwapChainImageView(imageIndex), 
                         gui, uniformShaderVariables);

        //std::cout << "after lightPassManager::Execute()" << std::endl;

        VkResult result = vkEndCommandBuffer(commandBuffer);
        if (result != VK_SUCCESS) {
            std::cerr << "vkEndCommandBuffer failed: " << result << std::endl;
            RBLOG_FATAL("failed to record command buffer!");
            throw std::runtime_error("failed to record command buffer!");
        }
        //std::cout << "RBApplication::Execute()" << std::endl;
    }

    void RBApplication::updateDirtyDescriptorSets()
    {
        if(descriptorSetsUpdate)
        {
            vkDeviceWaitIdle(device.device);

            for(int i = 0; i < updatedDescriptors.size(); i++)
            {
                for(int j = 0; j < updatedDescriptors[i]->imagesInfo.size(); j++)
                {
                    if(updatedDescriptors[i]->imagesInfo[j].needUpdate)
                    {
                        updatedDescriptors[i]->refreshTextureImage(j, updatedDescriptors[i]->imagesInfo[j].path);
                        updatedDescriptors[i]->updateDescriptorSetsTextureImage(j);
                        updatedDescriptors[i]->imagesInfo[j].needUpdate = false;
                    }
                }
            }

            for (int i = 0; i < oldImageResourceVec.size(); i++)
            {
                oldImageResourceVec[i].Reset(&device);                    
            }

            updatedDescriptors.clear();
            oldImageResourceVec.clear();
            descriptorSetsUpdate = false;
            deferredFrameCount = 0;
        }
        //RBLOG_INFO("updateDirtyDescriptorSets");
    }

    void RBApplication::drawFrame()
    {
        //for function 
        processFileEvents();

        vkWaitForFences(device.device, 1, &swapChain.inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

        if (windows.framebufferResized)
        {
            windows.framebufferResized = false;
            vkDeviceWaitIdle(device.device);
            gBufferPass.clearFrameBuffers();
            descriptorsAttachment.ReleaseAllResource();
            descriptorsBloomPrefilter.ReleaseAllResource();
            descriptorsBloomBlur.ReleaseAllResource();
            descriptorsPostProcess.ReleaseAllResource();
            swapChain.recreateSwapChain(nullptr);
            RBSwapChain::SetSwapChainExtent(device, windows);

            auto lightingShaderGuid = GetAssetRegistry()->GetGuid(LIGHTING_SHADER_PATH);
            RBShaderDefinition* shaderDefLighting = GetShaderDefinition(lightingShaderGuid.value());
            auto lightingGuidVertex = GetAssetRegistry()->GetGuid(shaderDefLighting->GetData().stages[0].path).value();
            auto lightingGuidFragment = GetAssetRegistry()->GetGuid(shaderDefLighting->GetData().stages[1].path).value();
            descriptorsAttachment.InitializeDescriptorsFrameBuffer(swapChainExtent, attachmentParams, depthParams, resourceShader.GetReflection(lightingGuidVertex), resourceShader.GetReflection(lightingGuidFragment), true);

            auto postProcessShaderGuid = GetAssetRegistry()->GetGuid(POST_PROCESS_SHADER_PATH);
            RBShaderDefinition* shaderDefPostProcess = GetShaderDefinition(postProcessShaderGuid.value());
            auto postProcessGuidVertex = GetAssetRegistry()->GetGuid(shaderDefPostProcess->GetData().stages[0].path).value();
            auto postProcessGuidFragment = GetAssetRegistry()->GetGuid(shaderDefPostProcess->GetData().stages[1].path).value();
            TextureParams postProcessAttachmentParams = attachmentParams;
            postProcessAttachmentParams.format = swapChain.swapChainImageFormat;
            descriptorsPostProcess.InitializeDescriptorsFrameBuffer(swapChainExtent, postProcessAttachmentParams, depthParams, resourceShader.GetReflection(postProcessGuidVertex), resourceShader.GetReflection(postProcessGuidFragment), false);
            descriptorsBloomPrefilter.InitializeMiddleDescriptors(descriptorsPostProcess, swapChainExtent, msaaSamples, resourceShader.GetReflection(postProcessGuidVertex), resourceShader.GetReflection(postProcessGuidFragment), false);
            descriptorsBloomBlur.InitializeMiddleDescriptors(descriptorsPostProcess, swapChainExtent, msaaSamples, resourceShader.GetReflection(postProcessGuidVertex), resourceShader.GetReflection(postProcessGuidFragment), false, 5);

            gBufferPass.createGraphicsPipeline();
            skyPassManager.createGraphicsPipeline();
            lightPassManager.createGraphicsPipeline();
            postProcessManager.createGraphicsPipeline();
        }

        //update descriptor sets if needed
        updateDirtyDescriptorSets();

        uint32_t imageIndex;
        VkResult result = vkAcquireNextImageKHR(device.device, swapChain.swapChain, UINT64_MAX, swapChain.imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            windows.framebufferResized = true;
            return;
        }
        else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
        {
            RBLOG_FATAL("failed to acquire swap chain image!");
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        vkResetFences(device.device, 1, &swapChain.inFlightFences[currentFrame]);

        updateUniformBuffer(currentFrame);

        result = vkResetCommandBuffer(commandBuffer.commandBuffers[currentFrame], /*vkCommandBufferResetFlagBits*/ 0);
        if (result != VK_SUCCESS) {
            RBLOG_FATAL("failed to reset command buffer!");
            throw std::runtime_error("failed to reset command buffer!");
        }

        recordCommandBuffer(commandBuffer.commandBuffers[currentFrame], imageIndex);

        //submit the command buffer
        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

        VkSemaphore waitSemaphores[] = {swapChain.imageAvailableSemaphores[currentFrame]};
        VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer.commandBuffers[currentFrame];

        VkSemaphore signalSemaphores[] = {swapChain.renderFinishedSemaphores[currentFrame]};
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;
        result = vkQueueSubmit(device.graphicsQueue, 1, &submitInfo, swapChain.inFlightFences[currentFrame]);
        if (result != VK_SUCCESS)
        {
            std::cerr << "vkQueueSubmit failed with VkResult: " << result << std::endl;
            RBLOG_FATAL("vkQueueSubmit failed with VkResult: %d", result);
            throw std::runtime_error("failed to submit draw command buffer!");
        }

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;

        VkSwapchainKHR swapChains[] = {swapChain.swapChain};
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapChains;
        presentInfo.pImageIndices = &imageIndex;

        result = vkQueuePresentKHR(device.presentQueue, &presentInfo);
        
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || windows.framebufferResized)
        {
            windows.framebufferResized = true;
        }
        else if (result != VK_SUCCESS) 
        {
            RBLOG_FATAL("failed to present swap chain image!");
            throw std::runtime_error("failed to present swap chain image!");
        }

        currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
    }

    void RBApplication::processFileEvents()
    {
        std::lock_guard<std::mutex> lock(m_EventMutex);
        while (!m_FileEventQueue.empty()) 
        {
            std::string path = m_FileEventQueue.front();
            m_FileEventQueue.pop();
            std::cout << "[DrawFrame] File event: " << path << std::endl;
        }
    }

}

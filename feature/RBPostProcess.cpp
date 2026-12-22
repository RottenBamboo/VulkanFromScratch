//
// Created by rottenbamboo on 2026/12/02.
//

#include "RBPostProcess.h"
#include "RBPipelineUtils.h"
namespace RottenBamboo 
{
    void RBPostProcess::setupShaders()
    {
        shaderStageInfos.clear();

        std::string vertexPath = rbDescriptors.shaderReflections[0].vertexSR->shaderPath;
        std::string fragmentPath = rbDescriptors.shaderReflections[0].fragmentSR->shaderPath;

        fillShaderModule(GET_RESOURCE_ROOT_DIR + vertexPath, VK_SHADER_STAGE_VERTEX_BIT, "main", vertShaderModule);
        fillShaderModule(GET_RESOURCE_ROOT_DIR + fragmentPath, VK_SHADER_STAGE_FRAGMENT_BIT, "main", fragShaderModule);
    }

    void RBPostProcess::fillShaderModule(const std::string& shaderName, VkShaderStageFlagBits stage, const char* pName, RBShaderModule &shaderModule)
    {
        auto shaderCode = RBPipelineUtils::readFile(shaderName);
        VkPipelineShaderStageCreateInfo shaderStageInfo{};

        shaderModule.createShaderModule(rbDevice, shaderCode);

        shaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStageInfo.pNext = nullptr;
        shaderStageInfo.stage = stage;
        shaderStageInfo.module = shaderModule.get();
        shaderStageInfo.pName = "main";
        shaderStageInfos.push_back(shaderStageInfo);
        std::cout << "RBPostProcess::~fillShaderModule()" << std::endl;

    }

    void RBPostProcess::setupPipelineStates()
    {
        RBPipelineManager::setupPipelineStates();
        std::cout << "RBPostProcess::setupPipelineStates()" << std::endl;
    }

    void RBPostProcess::createGraphicsPipelines(const VkGraphicsPipelineCreateInfo &pipelineInfo)
    {
        RBPipelineManager::createGraphicsPipelines(pipelineInfo);
        std::cout << "RBPostProcess::createGraphicsPipelines()" << std::endl;
    }
    void RBPostProcess::createFrameBuffers() 
    {
 
    }
    
    void RBPostProcess::setResourceCount()
    {

    }
    
    void RBPostProcess::setupAttachments()
    {
        SwapChainSupportDetails swapChainSupport = querySwapChainSupport(rbDevice.physicalDevice, rbDevice.surface);

        VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);

        fillColorAttachment(surfaceFormat.format, msaaSamples, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        fillColorResolveAttachment(surfaceFormat.format, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        fillDepthAttachment(findDepthFormat(), msaaSamples, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
        
        colorFormats.assign(pureColorAttachmentCount, colorAttachmentDescription.format);
        
        std::cout << "RBPostProcess::setupAttachments()" << std::endl;
    }
    
    void RBPostProcess::fillGraphicsPipelineCreateInfo(uint32_t stageCount,
                                        const VkPipelineShaderStageCreateInfo* pStages,
                                        const VkPipelineVertexInputStateCreateInfo* pVertexInputState,
                                        const VkPipelineInputAssemblyStateCreateInfo* pInputAssemblyState,
                                        const VkPipelineTessellationStateCreateInfo* pTessellationState,
                                        const VkPipelineViewportStateCreateInfo* pViewportState,
                                        const VkPipelineRasterizationStateCreateInfo* pRasterizationState,
                                        const VkPipelineMultisampleStateCreateInfo* pMultisampleState,
                                        const VkPipelineDepthStencilStateCreateInfo* pDepthStencilState,
                                        const VkPipelineColorBlendStateCreateInfo* pColorBlendState,
                                        const VkPipelineDynamicStateCreateInfo* pDynamicState,
                                        VkPipelineLayout layout,
                                        uint32_t subpass,
                                        VkPipeline basePipelineHandle,
                                        int32_t basePipelineIndex
                                        )
    {
        RBPipelineManager::fillGraphicsPipelineCreateInfo(stageCount, pStages, pVertexInputState, pInputAssemblyState, pTessellationState, pViewportState, pRasterizationState, pMultisampleState, pDepthStencilState, pColorBlendState, pDynamicState, layout, subpass, basePipelineHandle, basePipelineIndex);
        std::cout << "RBPostProcess::fillGraphicsPipelineCreateInfo()" << std::endl;
    }

    void RBPostProcess::createGraphicsPipeline()
    {
        setupShaders();

        setupPipelineStates();

        rbPipelineLayoutManager.fillPipelineLayoutInfo(&rbDescriptors.descriptorSetManager.descriptorSetLayoutManager.descriptorSetLayout);
        VkPushConstantRange pushConstant{};
        pushConstant.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        pushConstant.size = sizeof(int32_t);
        rbPipelineLayoutManager.pipelineLayoutInfo.pushConstantRangeCount = 1;
        rbPipelineLayoutManager.pipelineLayoutInfo.pPushConstantRanges = &pushConstant;
        rbPipelineLayoutManager.createPipelineLayout();

        fillGraphicsPipelineCreateInfo(2, shaderStageInfos.data(), &vertexInputInfo, &inputAssembly, nullptr, &viewportState, &rasterizer, &multisampling, &depthStencil, &colorBlending, nullptr, rbPipelineLayoutManager.pipelineLayout, 0, VK_NULL_HANDLE, -1);

        createGraphicsPipelines(pipelineInfo);

        createBloomPipelines();

        createBloomResources();

        std::cout << "RBPostProcess::createGraphicsPipeline()" << std::endl;
    }

    RBPostProcess::RBPostProcess(int colorAttachmentCount, bool bResolveAttachment, bool bDephAttament, RBDevice &device, RBDescriptors &descriptors, RBDescriptors &bloomPrefilterDescriptors, RBDescriptors &bloomBlurDescriptors, const RBPipelineConfig &config, VkImageLayout layout)
    : RBPipelineManager(colorAttachmentCount, bResolveAttachment, bDephAttament, device, layout), rbDescriptors(descriptors), rbPipelineConfig(config),
            vertShaderModule(device), fragShaderModule(device), bloomFragShaderModule(device), bloomBlurFragShaderModule(device), rbBloomPrefilterDescriptors(bloomPrefilterDescriptors), rbBloomBlurDescriptors(bloomBlurDescriptors)
    {
        std::cout << "RBPostProcess::RBPostProcess()" << std::endl;
        useDynamicRendering = true;
    }

    void RBPostProcess::InitializeGraphicPipeline()
    {
        createGraphicsPipeline();
        std::cout << "RBPostProcess::InitializeGraphicPipeline()" << std::endl;
    }
    void RBPostProcess::fillDepthStencilStateCreateInfo()
    {
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.flags = 0;
        depthStencil.depthTestEnable = VK_TRUE;
        depthStencil.depthWriteEnable = VK_TRUE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;
        depthStencil.front = {};
        depthStencil.back = {};
        depthStencil.minDepthBounds = 0.0f;
        depthStencil.maxDepthBounds = 1.0f;
        std::cout << "RBPostProcess::fillDepthStencilStateCreateInfo()" << std::endl;
    }

    RBPostProcess::~RBPostProcess()
    {
        if (bloomPipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomPipeline, nullptr);
            bloomPipeline = VK_NULL_HANDLE;
        }
        if (bloomBlurPipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomBlurPipeline, nullptr);
            bloomBlurPipeline = VK_NULL_HANDLE;
        }
        if (bloomUpsamplePipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomUpsamplePipeline, nullptr);
            bloomUpsamplePipeline = VK_NULL_HANDLE;
        }
        std::cout << "RBPostProcess::~RBPostProcess()" << std::endl;
    }

    void RBPostProcess::createBloomPipelines()
    {
        if (bloomPipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomPipeline, nullptr);
            bloomPipeline = VK_NULL_HANDLE;
        }
        if (bloomBlurPipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomBlurPipeline, nullptr);
            bloomBlurPipeline = VK_NULL_HANDLE;
        }
        if (bloomUpsamplePipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(rbDevice.device, bloomUpsamplePipeline, nullptr);
            bloomUpsamplePipeline = VK_NULL_HANDLE;
        }
        std::string bloomPrefilterFragPath = rbBloomPrefilterDescriptors.shaderReflections[0].fragmentSR->shaderPath;
        std::string bloomBlurFragPath = rbBloomBlurDescriptors.shaderReflections[0].fragmentSR->shaderPath;
        const auto bloomCode = RBPipelineUtils::readFile(GET_RESOURCE_ROOT_DIR + bloomPrefilterFragPath);
        const auto bloomBlurCode = RBPipelineUtils::readFile(GET_RESOURCE_ROOT_DIR + bloomBlurFragPath);
        bloomFragShaderModule.createShaderModule(rbDevice, bloomCode);
        bloomBlurFragShaderModule.createShaderModule(rbDevice, bloomBlurCode);

        VkPipelineShaderStageCreateInfo bloomFragmentStage{};
        bloomFragmentStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        bloomFragmentStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        bloomFragmentStage.module = bloomFragShaderModule.get();
        bloomFragmentStage.pName = "main";

        VkPipelineShaderStageCreateInfo blurFragmentStage{};
        blurFragmentStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        blurFragmentStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        blurFragmentStage.module = bloomBlurFragShaderModule.get();
        blurFragmentStage.pName = "main";

        // All three passes share the post-process descriptor layout and render state.
        VkPipelineShaderStageCreateInfo stages[] = {shaderStageInfos[0], bloomFragmentStage};
        VkGraphicsPipelineCreateInfo passPipelineInfo = pipelineInfo;
        passPipelineInfo.pStages = stages;
        passPipelineInfo.stageCount = 2;
        const VkDynamicState bloomStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo bloomDynamicState{};
        bloomDynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        bloomDynamicState.dynamicStateCount = 2;
        bloomDynamicState.pDynamicStates = bloomStates;
        passPipelineInfo.pDynamicState = &bloomDynamicState;

        if (vkCreateGraphicsPipelines(rbDevice.device, VK_NULL_HANDLE, 1, &passPipelineInfo, nullptr, &bloomPipeline) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to create bloom extraction pipeline");
        }

        stages[1] = blurFragmentStage;
        if (vkCreateGraphicsPipelines(rbDevice.device, VK_NULL_HANDLE, 1, &passPipelineInfo, nullptr, &bloomBlurPipeline) != VK_SUCCESS)
        {
            vkDestroyPipeline(rbDevice.device, bloomPipeline, nullptr);
            bloomPipeline = VK_NULL_HANDLE;
            throw std::runtime_error("Failed to create bloom blur pipeline");
        }

        VkPipelineColorBlendAttachmentState blendAttachment = colorBlendAttachments[0];
        blendAttachment.blendEnable = VK_TRUE;
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
        VkPipelineColorBlendStateCreateInfo blendState = colorBlending;
        blendState.pAttachments = &blendAttachment;
        passPipelineInfo.pColorBlendState = &blendState;
        if (vkCreateGraphicsPipelines(rbDevice.device, VK_NULL_HANDLE, 1, &passPipelineInfo, nullptr, &bloomUpsamplePipeline) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to create bloom upsample pipeline");
        }
    }

    void RBPostProcess::createBloomResources()
    {
        if (useDynamicRendering)
        {
            return;
        }

        auto& scene = rbDescriptors.rbImageManager.imageBundles[0];
        for (auto descriptorSet : rbDescriptors.descriptorSetManager.descriptorSets)
        {
            VkWriteDescriptorSet write{};
            write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet = descriptorSet;
            write.dstBinding = 2;
            write.descriptorCount = 1;
            write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            write.pImageInfo = &scene.imageInfo;
            vkUpdateDescriptorSets(rbDevice.device, 1, &write, 0, nullptr);
        }
    }

    void RBPostProcess::RenderBloom(VkCommandBuffer commandBuffer, VkRenderPassBeginInfo renderPassInfo, RBDescriptors& descriptors, VkImage image, VkImageView imageView, RBGUI& gui, UniformBufferShaderVariables& uniformMatirx)
    {
        auto& bloom = descriptors.rbImageManager.imageBundles[1];
        transitionImage(commandBuffer, bloom.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

        renderBloomPrefilter(commandBuffer, renderPassInfo.renderArea, bloom);
        renderBloomPyramid(commandBuffer, renderPassInfo.renderArea, bloom);
    }

    void RBPostProcess::renderBloomPrefilter(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& bloom)
    {
        VkDescriptorSet descriptorSet = rbBloomPrefilterDescriptors.descriptorSetManager.descriptorSets[currentFrame * 2];
        renderBloomPass(commandBuffer, renderArea, bloom, bloomPipeline, descriptorSet, nullptr);
    }

    void RBPostProcess::renderBloomPyramid(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& bloom)
    {
        auto& levels = rbBloomBlurDescriptors.rbImageManager.imageBundles;
        const uint32_t sourceCount = 2 + static_cast<uint32_t>(levels.size());
        const uint32_t frameOffset = currentFrame * sourceCount;
        std::vector<VkRect2D> levelAreas;
        VkRect2D levelArea{{0, 0}, renderArea.extent};
        const int32_t downsample = 0;
        const int32_t upsample = 1;

        for (uint32_t level = 0; level < levels.size(); ++level)
        {
            levelArea.extent.width = std::max(1u, levelArea.extent.width / 2);
            levelArea.extent.height = std::max(1u, levelArea.extent.height / 2);
            levelAreas.push_back(levelArea);
            transitionImage(commandBuffer, levels[level].image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
            VkDescriptorSet descriptorSet = rbBloomBlurDescriptors.descriptorSetManager.descriptorSets[frameOffset + 1 + level];
            renderBloomPass(commandBuffer, levelArea, levels[level], bloomBlurPipeline, descriptorSet, &downsample);
        }

        for (size_t level = levels.size(); level > 0; --level)
        {
            auto& target = level == 1 ? bloom : levels[level - 2];
            VkRect2D targetArea = level == 1 ? renderArea : levelAreas[level - 2];
            transitionImage(commandBuffer, target.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
            VkDescriptorSet descriptorSet = rbBloomBlurDescriptors.descriptorSetManager.descriptorSets[frameOffset + 1 + level];
            renderBloomPass(commandBuffer, targetArea, target, bloomUpsamplePipeline, descriptorSet, &upsample, VK_ATTACHMENT_LOAD_OP_LOAD);
        }
    }

    void RBPostProcess::renderBloomPass(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& target,
                                        VkPipeline pipeline, VkDescriptorSet descriptorSet, const int32_t* sampleMode,
                                        VkAttachmentLoadOp loadOp)
    {
        VkRenderingAttachmentInfo attachment = makeAttachment(target.imageView, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                               loadOp, VK_ATTACHMENT_STORE_OP_STORE, {});
        VkRenderingInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea = renderArea;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &attachment;
        vkCmdBeginRendering(commandBuffer, &renderingInfo);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        VkViewport bloomViewport{};
        bloomViewport.x = static_cast<float>(renderArea.offset.x);
        bloomViewport.y = static_cast<float>(renderArea.offset.y);
        bloomViewport.width = static_cast<float>(renderArea.extent.width);
        bloomViewport.height = static_cast<float>(renderArea.extent.height);
        bloomViewport.maxDepth = 1.0f;
        vkCmdSetViewport(commandBuffer, 0, 1, &bloomViewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &renderArea);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, rbPipelineLayoutManager.pipelineLayout, 0, 1,
                                &descriptorSet, 0, nullptr);
        if (sampleMode != nullptr)
        {
            vkCmdPushConstants(commandBuffer, rbPipelineLayoutManager.pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                               sizeof(*sampleMode), sampleMode);
        }
        vkCmdDraw(commandBuffer, 3, 1, 0, 0);
        vkCmdEndRendering(commandBuffer);
        transitionImage(commandBuffer, target.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    void RBPostProcess::Execute(VkCommandBuffer commandBuffer, VkRenderPassBeginInfo renderPassInfo, RBDescriptors& descriptors, VkImage image, VkImageView imageView, RBGUI& gui, UniformBufferShaderVariables& uniformMatirx) 
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);
        if(useDynamicRendering)
        {
            //bloom pass
            RenderBloom(commandBuffer, renderPassInfo, descriptors, image, imageView, gui, uniformMatirx);
            transitionImage(commandBuffer, image,
                            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                            VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

            VkClearValue clearValue{};
            if (renderPassInfo.pClearValues && renderPassInfo.clearValueCount > 0)
            {
                clearValue = renderPassInfo.pClearValues[0];
            }
            VkRenderingAttachmentInfo colorAttachment = makeAttachment(imageView, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                                       VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, clearValue);
            VkRenderingInfo renderingInfo{};
            renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
            renderingInfo.renderArea = renderPassInfo.renderArea;
            renderingInfo.layerCount = 1;
            renderingInfo.colorAttachmentCount = 1;
            renderingInfo.pColorAttachments = &colorAttachment;
            vkCmdBeginRendering(commandBuffer, &renderingInfo);
        }
        else
        {
            vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
        }
        
        // RenderBloom leaves the blur pipeline bound; restore the final composite pipeline.
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, rbPipelineLayoutManager.pipelineLayout, 0, 1, &descriptors.descriptorSetManager.descriptorSets[currentFrame], 0, nullptr);

        int32_t mode = useDynamicRendering ? 3 : 4;
        vkCmdPushConstants(commandBuffer, rbPipelineLayoutManager.pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(mode), &mode);

        vkCmdDraw(commandBuffer, 3, 1, 0, 0);

        gui.Render(commandBuffer, uniformMatirx);
        
        if(useDynamicRendering)
        {
            vkCmdEndRendering(commandBuffer);

            transitionImage(commandBuffer, image,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE);
        }
        else
        {
            vkCmdEndRenderPass(commandBuffer);
        }
    }
}
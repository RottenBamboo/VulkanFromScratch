//
// Created by rottenbamboo on 2026/12/02.
//

#pragma once

#include <fstream>
#include "RBCommon.h"
#include "RBPipelineManager.h"
#include "RBPipelineConfig.h"
#include "RBShaderModule.h" // Added to define RBShaderModule
#include "RBMesh.h"
#include "../editors/RBGUI.h"
#include <stdexcept>
#include <iostream>
namespace RottenBamboo 
{
    class RBPostProcess : public RBPipelineManager 
    {

     protected:

        RBPipelineConfig rbPipelineConfig;

        void setupShaders() override;

        void setupPipelineStates() override;

        void setupAttachments() override;

        void setResourceCount() override;

        void createFrameBuffers() override;

    public:

        RBDescriptors &rbDescriptors;

        void createGraphicsPipelines(const VkGraphicsPipelineCreateInfo &pipelineInfo) override;

        ~RBPostProcess() override;

        void createGraphicsPipeline() override;

        void InitializeGraphicPipeline() override;

        RBPostProcess(int colorAttachmentCount, bool bResolveAttachment, bool bDephAttament, RBDevice &device, RBDescriptors &descriptors, RBDescriptors &bloomPrefilterDescriptors, RBDescriptors &bloomBlurDescriptors, const RBPipelineConfig &config, VkImageLayout layout);

        void fillGraphicsPipelineCreateInfo(uint32_t stageCount,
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
        ) override;

        void fillDepthStencilStateCreateInfo() override;

        virtual void fillShaderModule(const std::string& shaderName, VkShaderStageFlagBits stage, const char* pName, RBShaderModule &shaderModule);

        virtual void Execute(VkCommandBuffer commandBuffer, VkRenderPassBeginInfo renderPassInfo, RBDescriptors& descriptors, VkImage image, VkImageView imageView, RBGUI& gui, UniformBufferShaderVariables& uniformMatirx);

        void RenderBloom(VkCommandBuffer commandBuffer, VkRenderPassBeginInfo renderPassInfo, RBDescriptors& descriptors, VkImage image, VkImageView imageView, RBGUI& gui, UniformBufferShaderVariables& uniformMatirx);

        void GetShaderReflection();
    private:

        RBShaderModule vertShaderModule;

        RBShaderModule fragShaderModule;

        RBShaderModule bloomFragShaderModule;

        RBShaderModule bloomBlurFragShaderModule;

        VkPipeline bloomPipeline = VK_NULL_HANDLE;

        VkPipeline bloomBlurPipeline = VK_NULL_HANDLE;

        VkPipeline bloomUpsamplePipeline = VK_NULL_HANDLE;

        RBDescriptors &rbBloomPrefilterDescriptors;
        
        RBDescriptors &rbBloomBlurDescriptors;

        void createBloomResources();

        void createBloomPipelines();

        void renderBloomPass(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& target,
                             VkPipeline pipeline, VkDescriptorSet descriptorSet, const int32_t* sampleMode,
                             VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE);

        void renderBloomPrefilter(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& bloom);

        void renderBloomPyramid(VkCommandBuffer commandBuffer, VkRect2D renderArea, RBImageBundle& bloom);
    };
}
//
// Created by rottenbamboo on 2026/12/02.
//

#pragma once

#include <fstream>
#include "RBCommon.h"
#include "RBPipelineManager.h"
#include "RBPipelineConfig.h"
#include "RBShaderModule.h" // Added to define RBShaderModule
#include "RBResourceManager.h"
#include <stdexcept>
#include <iostream>
namespace RottenBamboo 
{
    class RBPostProcess
    {
    public:
        RBPostProcess();

        ~RBPostProcess();
    };
}
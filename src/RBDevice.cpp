//
// Created by rottenbamboo on 2023/5/24.
//

#include "RBDevice.h"


namespace RottenBamboo 
{

    VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo, const VkAllocationCallbacks *pAllocator, VkDebugUtilsMessengerEXT *pDebugMessenger) {
        auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
        if (func != nullptr) 
        {
            return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
        } 
        else 
        {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
        std::cout << "RBDevice::CreateDebugUtilsMessengerEXT()" << std::endl;
        RBLOG_INFO("RBDevice::CreateDebugUtilsMessengerEXT()");
    }

    void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks *pAllocator) {
        auto func = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
        if (func != nullptr) 
        {
            func(instance, debugMessenger, pAllocator);
        }
        std::cout << "RBDevice::DestroyDebugUtilsMessengerEXT()" << std::endl;
        RBLOG_INFO("RBDevice::DestroyDebugUtilsMessengerEXT()");
    }

    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
            VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
            VkDebugUtilsMessageTypeFlagsEXT messageType,
            const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
            void *pUserData) 
    {
        if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) 
        {
            const char* message = (pCallbackData != nullptr && pCallbackData->pMessage != nullptr)
                ? pCallbackData->pMessage
                : "(null)";
            RBLOG_FATAL("validation layer: %s", message);
            std::cerr << "validation layer: " << message << std::endl;
        }

        std::cout << "RBDevice::debugCallback()" << std::endl;
        RBLOG_INFO("RBDevice::debugCallback()");
        return VK_FALSE;
    }

    void RBDevice::InitializeDevice()
    {
        createInstance();
        setupDebugMessenger();
        createSurface(rbWindows);
        pickPhysicalDevice();
        createLogicalDevice();
        InitializeDeviceProperties();
        std::cout << "RBDevice::InitializeDevice()" << std::endl;
        RBLOG_INFO("RBDevice::InitializeDevice()");
    }

    RBDevice::RBDevice(RBWindows& window) : rbWindows(window)
    {

    }

    RBDevice::~RBDevice() 
    {
        vkDestroyDevice(device, nullptr);
        if (enableValidationLayers) 
        {
            DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
        }
        vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyInstance(instance, nullptr);
        std::cout << "RBDevice::~RBDevice()" << std::endl;
        RBLOG_INFO("RBDevice::~RBDevice()");
    }

    QueueFamilyIndices RBDevice::findQueueFamilies(VkPhysicalDevice device) 
    {
        QueueFamilyIndices indices;

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

        int i = 0;
        for (const auto &queueFamily: queueFamilies) 
        {
            if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) 
            {
                indices.graphicsFamily = i;
            }

            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);

            if (presentSupport) 
            {
                indices.presentFamily = i;
            }

            if (indices.isComplete()) 
            {
                break;
            }

            i++;
        }
        std::cout << "RBDevice::findQueueFamilies()" << std::endl;
        RBLOG_INFO("RBDevice::findQueueFamilies()");
        return indices;
    }


    bool RBDevice::checkDeviceExtensionSupport(VkPhysicalDevice device) 
    {
        uint32_t extensionCount;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> availableExtensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());
        std::set < std::string > requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());
        for (const auto &extension: availableExtensions) 
        {
            requiredExtensions.erase(extension.extensionName);
        }
        std::cout << "RBDevice::checkDeviceExtensionSupport()" << std::endl;
        RBLOG_INFO("RBDevice::checkDeviceExtensionSupport()");
        return requiredExtensions.empty();
    }
    bool RBDevice::IsDeviceExtensionSupport(VkPhysicalDevice device, const char* checkExtensions) 
    {
        uint32_t extensionCount = 0;
        vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
    
        std::vector<VkExtensionProperties> extensions(extensionCount);
        vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());
        for (const auto& ext : extensions) 
        {
            if (strcmp(ext.extensionName, checkExtensions) == 0) 
            {
                return true;
            }
        }
        RBLOG_INFO("RBDevice::IsDeviceExtensionSupport()");
        return false;
    }

    // void RBDevice::createSurface(RBWindows& window) {
    //     if (glfwCreateWindowSurface(instance, window.GetWindow(), nullptr, &surface) != VK_SUCCESS) {
    //         throw std::runtime_error("failed to create window surface!");
    //     }
    //     std::cout << "RBDevice::createSurface()" << std::endl;
    // }
    void RBDevice::createSurface(RBWindows& window) 
    {
        if (!SDL_Vulkan_CreateSurface(window.GetWindow(), instance, nullptr, &surface)) 
        {
            RBLOG_FATAL("failed to create Vulkan window surface with SDL!");
            throw std::runtime_error("failed to create Vulkan window surface with SDL!");
        }
        std::cout << "RBDevice::createSurface()" << std::endl;
        RBLOG_INFO("RBDevice::createSurface()");
    }

    void RBDevice::setupDebugMessenger() 
    {
#ifdef __ANDROID__
        // Android: 完全跳过调试消息设置
        LOG_INFO("Skipping debug messenger setup on Android");
        return;
#else
        // 桌面端原有代码
        if (!enableValidationLayers) 
        {
            return;
        }

        VkDebugUtilsMessengerCreateInfoEXT createInfo;
        populateDebugMessengerCreateInfo(createInfo);

        if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr, &debugMessenger) != VK_SUCCESS) 
        {
            RBLOG_FATAL("failed to set up debug messenger!");
            throw std::runtime_error("failed to set up debug messenger!");
        }
#endif
        std::cout << "RBDevice::setupDebugMessenger()" << std::endl;
        RBLOG_INFO("RBDevice::setupDebugMessenger()");
    }

    void RBDevice::InitializeDeviceProperties() 
    {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(physicalDevice, &props);
        m_minUniformBufferAlignment = props.limits.minUniformBufferOffsetAlignment;
        m_minStorageBufferOffsetAlignment = props.limits.minStorageBufferOffsetAlignment;
        m_minTexelBufferOffsetAlignment = props.limits.minTexelBufferOffsetAlignment;
    }

    VkDeviceSize RBDevice::GetUniformBufferAlignedSize(int originSize) 
    {
        VkDeviceSize size = originSize;
        return (size + m_minUniformBufferAlignment - 1) & ~(m_minUniformBufferAlignment - 1);
    }

    VkSampleCountFlagBits RBDevice::getMaxUsableSampleCount() 
    {
        VkPhysicalDeviceProperties physicalDeviceProperties;
        vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
        VkSampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
        if (counts & VK_SAMPLE_COUNT_64_BIT) { return VK_SAMPLE_COUNT_64_BIT; }
        if (counts & VK_SAMPLE_COUNT_32_BIT) { return VK_SAMPLE_COUNT_32_BIT; }
        if (counts & VK_SAMPLE_COUNT_16_BIT) { return VK_SAMPLE_COUNT_16_BIT; }
        if (counts & VK_SAMPLE_COUNT_8_BIT) { return VK_SAMPLE_COUNT_8_BIT; }
        if (counts & VK_SAMPLE_COUNT_4_BIT) { return VK_SAMPLE_COUNT_4_BIT; }
        if (counts & VK_SAMPLE_COUNT_2_BIT) { return VK_SAMPLE_COUNT_2_BIT; }
        return VK_SAMPLE_COUNT_1_BIT;
        std::cout << "RBDevice::getMaxUsableSampleCount()" << std::endl;
            RBLOG_INFO("RBDevice::getMaxUsableSampleCount()");
    }

    bool RBDevice::isDeviceSuitable(VkPhysicalDevice& device) 
    {
        QueueFamilyIndices indices = findQueueFamilies(device);

        bool extensionSupported = checkDeviceExtensionSupport(device);

        vulkanVersion = queryVersion14Support(device) ? VULKAN_VERSION::VULKAN_1_4 : (queryVersion13Support(device) ? VULKAN_VERSION::VULKAN_1_3 : VULKAN_VERSION::VULKAN_1_2);

        bool swapChainAdequate = false;
        if (extensionSupported) 
        {
            SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device, surface);
            swapChainAdequate = !swapChainSupport.formats.empty() && !swapChainSupport.presentModes.empty();
        }

        std::cout << "RBDevice::isDeviceSuitable()" << std::endl;
        RBLOG_INFO("RBDevice::isDeviceSuitable()");
        
        return indices.graphicsFamily.has_value() && extensionSupported && swapChainAdequate;
    }

    bool RBDevice::queryVersion13Support(VkPhysicalDevice& device)
    {
        //Query for Vulkan 1.3 features
	    VkPhysicalDeviceFeatures2                       query_device_features2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
	    VkPhysicalDeviceVulkan13Features                query_vulkan13_features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
	    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT query_extended_dynamic_state_features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT};

	    query_device_features2.pNext  = &query_vulkan13_features;
	    query_vulkan13_features.pNext = &query_extended_dynamic_state_features;
        vkGetPhysicalDeviceFeatures2(device, &query_device_features2);

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);
        if (props.apiVersion < VK_API_VERSION_1_3)
        {
            std::cout << "vulkan1.3 is not supported" << std::endl;
            RBLOG_INFO("Vulkan1.3 is not supported");
            return false;
        }

        if (!query_vulkan13_features.dynamicRendering)
	    {
            return false;
	    }

	    if (!query_vulkan13_features.synchronization2)
	    {
            return false;
	    }

	    if (!query_extended_dynamic_state_features.extendedDynamicState)
	    {
            return false;
	    }
        return true;
    }

    
    bool RBDevice::queryVersion14Support(VkPhysicalDevice& device)
    {
        //Query for Vulkan 1.4 features
	    VkPhysicalDeviceFeatures2                       query_device_features2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
	    VkPhysicalDeviceVulkan14Features                query_vulkan14_features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};

	    query_device_features2.pNext  = &query_vulkan14_features;
        vkGetPhysicalDeviceFeatures2(device, &query_device_features2);

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(device, &props);
        if (props.apiVersion < VK_API_VERSION_1_4)
        {
            std::cout << "vulkan1.4 is not supported" << std::endl;
            RBLOG_INFO("Vulkan1.4 is not supported");
            return false;
        }

        if (!query_vulkan14_features.dynamicRenderingLocalRead)
	    {
            return false;
	    }
        return true;
    }

    void RBDevice::pickPhysicalDevice() 
    {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
        if (deviceCount == 0) {
            RBLOG_FATAL("failed to find GPUs with Vulkan support!");
            throw std::runtime_error("filed to find GPUs with Vulkan support!");
        } 
        else 
        {
            std::vector<VkPhysicalDevice> devices(deviceCount);
            vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
            for (auto &device: devices) 
            {
                if (isDeviceSuitable(device)) 
                {
                    physicalDevice = device;
                    this->msaaSamples = getMaxUsableSampleCount();
                    VkPhysicalDeviceProperties deviceProperties;
                    vkGetPhysicalDeviceProperties(device, &deviceProperties);
                    VkPhysicalDeviceType deviceType = deviceProperties.deviceType;
#ifdef __WINDOWS__
                    if(deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                    {
                        std::cout<<"Selected discrete GPU: " << deviceProperties.deviceName << std::endl;
                        break;
                    }
                    else                    
                    {
                        std::cout<<"Selected non-discrete GPU: " << deviceProperties.deviceName << std::endl;
                        break;
                    }
#else
                    break;
#endif
                }
            }

            if (physicalDevice == VK_NULL_HANDLE) 
            {
                RBLOG_FATAL("failed to find a suitable GPU!");
                throw std::runtime_error("failed to find a suitable GPU!");
            }
        }
        std::cout << "RBDevice::pickPhysicalDevice()" << std::endl;
        RBLOG_INFO("RBDevice::pickPhysicalDevice()");
    }

    void RBDevice::createLogicalDevice() 
    {
        QueueFamilyIndices indices = findQueueFamilies(physicalDevice);

        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        std::set < uint32_t > uniqueQueueFamilies = {indices.graphicsFamily.value(), indices.presentFamily.value()};
        float queuePriority = 1.0f;
        for (uint32_t queueFamily: uniqueQueueFamilies) 
        {
            VkDeviceQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo.queueFamilyIndex = queueFamily;
            queueCreateInfo.queueCount = 1;
            queueCreateInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(queueCreateInfo);
        }

        VkPhysicalDeviceFeatures deviceFeatures{};
        deviceFeatures.samplerAnisotropy = VK_TRUE;
        deviceFeatures.sampleRateShading = VK_TRUE;

        
        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.pEnabledFeatures = &deviceFeatures;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();
        
        void* featureTailNext = nullptr;
        if(vulkanVersion >= VULKAN_VERSION::VULKAN_1_3)
        {
            // Enable only specific Vulkan 1.3 features
	        VkPhysicalDeviceExtendedDynamicStateFeaturesEXT enable_extended_dynamic_state_features = 
            {
	            .sType                  = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
	            .extendedDynamicState   = VK_TRUE
            };

	        VkPhysicalDeviceVulkan13Features enable_vulkan13_features = 
            {
	            .sType                  = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
	            .pNext                  = &enable_extended_dynamic_state_features,
	            .synchronization2       = VK_TRUE,
	            .dynamicRendering       = VK_TRUE,
	        };

	        VkPhysicalDeviceFeatures2 enable_device_features2
            {
	            .sType                  = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
	            .pNext                  = &enable_vulkan13_features
            };
            createInfo.pNext = &enable_device_features2;

            if(vulkanVersion >= VULKAN_VERSION::VULKAN_1_4)
            {
	            VkPhysicalDeviceDynamicRenderingLocalReadFeaturesKHR enable_dynamic_rendering_local_read_features =
                {
	                .sType                      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_LOCAL_READ_FEATURES_KHR,
	                .dynamicRenderingLocalRead  = VK_TRUE
                };

                VkPhysicalDeviceVulkan14Features enable_vulkan14_features = 
                {
	                .sType                      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
	                .pNext                      = &enable_dynamic_rendering_local_read_features
                };

                enable_extended_dynamic_state_features.pNext = &enable_vulkan14_features;
            }
        }

        if (enableValidationLayers) 
        {
            createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
            createInfo.ppEnabledLayerNames = validationLayers.data();
        } 
        else 
        {
            createInfo.enabledLayerCount = 0;
        }
        
        if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &device) != VK_SUCCESS) 
        {
            RBLOG_FATAL("failed to create logical device!");
            throw std::runtime_error("failed to create logical device!");
        }

        vkGetDeviceQueue(device, indices.graphicsFamily.value(), 0, &graphicsQueue);
        vkGetDeviceQueue(device, indices.presentFamily.value(), 0, &presentQueue);
        std::cout << "RBDevice::createLogicalDevice()" << std::endl;
        RBLOG_INFO("RBDevice::createLogicalDevice()");
    }

    void RBDevice::populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &createInfo) 
    {
        createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        createInfo.pfnUserCallback = debugCallback;
        std::cout << "RBDevice::populateDebugMessengerCreateInfo()" << std::endl;
        RBLOG_INFO("RBDevice::populateDebugMessengerCreateInfo()");
    }

    std::vector<const char *> RBDevice::getRequiredExtensions() 
    {
#ifdef __ANDROID__
        // Android: return base extensions
        std::vector<const char*> extensions;
        extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
        extensions.push_back(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);
    
        // validation
        if (enableValidationLayers) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }
    
        return extensions;
#else
        // pc platform code
        uint32_t glfwExtensionCount = 0;
        const char* const* glfwExtensions;
        glfwExtensions = SDL_Vulkan_GetInstanceExtensions(&glfwExtensionCount);
        //glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        std::vector<const char *> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
        if (enableValidationLayers) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }
        std::cout << "RBDevice::getRequiredExtensions()" << std::endl;
        RBLOG_INFO("RBDevice::getRequiredExtensions()");

        return extensions;
#endif
    }

    bool RBDevice::checkValidationLayerSupport() 
    {
#ifdef __ANDROID__
        // Android: android disable check layer validation, so always return false
        LOG_INFO("Validation layers not supported on Android");
        return false;
#else
        uint32_t layerCount;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> avaliableLayers(layerCount);
        VkResult VKR = vkEnumerateInstanceLayerProperties(&layerCount, avaliableLayers.data());

        for (const char *layerName: validationLayers) 
        {
            bool layerFound = false;

            for (const auto &layerProperties: avaliableLayers) 
            {
                if (strcmp(layerName, layerProperties.layerName) == 0) 
                {
                    layerFound = true;
                    break;
                }
            }

            if (!layerFound) 
            {
                return false;
            }
        }

        if (VKR == VK_SUCCESS) 
        {
            std::cout << "available layer:\n";

            for (const auto &layer: avaliableLayers) 
            {
                std::cout << '\t' << layer.layerName << '\n';
            }
        }
        std::cout << "RBDevice::checkValidationLayerSupport()" << std::endl;
            RBLOG_INFO("RBDevice::checkValidationLayerSupport()");
        return true;
#endif
    }

    void RBDevice::createInstance() 
    {
#ifdef __ANDROID__
        LOG_INFO("Creating Vulkan instance on Android");

        // On Android, validation layers are generally not supported
        //enableValidationLayers = false;

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "VulkanApp";
        appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.pEngineName = "No Engine";
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.apiVersion = VK_API_VERSION_1_1;  // Android usually supports Vulkan 1.1 and above

        // Android specific extensions
        std::vector<const char*> extensions;
        extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
        extensions.push_back(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);

        // Try to add debug extension if available
        if (enableValidationLayers && checkValidationLayerSupport()) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        VkInstanceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        createInfo.ppEnabledExtensionNames = extensions.data();
        createInfo.enabledLayerCount = 0;  // Android usually does not support validation layers

        VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
        if (result != VK_SUCCESS) {
            LOG_ERROR("Failed to create Vulkan instance: %d", result);
            // On Android, do not throw exceptions, just return
            return;
        }

        LOG_INFO("Vulkan instance created successfully");
#else
        // desktop code
        if (enableValidationLayers && !checkValidationLayerSupport()) 
        {
            RBLOG_FATAL("validation layers requested, but not available!");
            throw std::runtime_error("validation layers requested, but not available!");
        }
        
            uint32_t apiVersion = VK_API_VERSION_1_0; 

        PFN_vkEnumerateInstanceVersion fpEnumerateInstanceVersion = 
        reinterpret_cast<PFN_vkEnumerateInstanceVersion>(vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"));

        if (fpEnumerateInstanceVersion != nullptr) 
        {
            fpEnumerateInstanceVersion(&apiVersion); 
        }
        //uint32_t apiVersion = props.apiVersion;
        if (apiVersion >= VK_API_VERSION_1_4)
        {
            RBLOG_INFO("Vulkan 1.4 is supported");
        }
        else if (apiVersion >= VK_API_VERSION_1_3)
        {
            RBLOG_INFO("Vulkan 1.3 is supported");
        }
        else if (apiVersion >= VK_API_VERSION_1_2)
        {
            RBLOG_INFO("Vulkan 1.2 is supported");
        }
        else if (apiVersion >= VK_API_VERSION_1_1)
        {
            RBLOG_INFO("Vulkan 1.1 is supported");
        }
        else if (apiVersion >= VK_API_VERSION_1_0)
        {
            RBLOG_INFO("Vulkan 1.0 is supported");
        }
        else
        {
            RBLOG_FATAL("Vulkan version is not supported");
            throw std::runtime_error("Vulkan version is not supported");
        }

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "HelloTriangle";
        appInfo.applicationVersion = apiVersion;
        appInfo.pEngineName = "WXEngine";
        appInfo.engineVersion = apiVersion;
        appInfo.apiVersion = apiVersion;

        //add portability extension
        bool bPortabilityExtension = (GetVersionMajor() > 1 || (GetVersionMajor() == 1 && GetVersionMinor() > 2));
        bPortabilityExtension &= IsDeviceExtensionSupport(this->physicalDevice, "VK_KHR_portability_enumeration");
        VkInstanceCreateInfo createInfo{};
        //#define VK_INSTANCE_CREATE_FLAG_BITS_MAX_ENUM bPortabilityExtension ? 0x7FFFFFFF : 0;
        #define VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR bPortabilityExtension ? 0x00000001 : 0;
        createInfo.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;

        auto extensions = getRequiredExtensions();
        if(bPortabilityExtension)
        {
            for (auto criticalExtension: criticalExtensions) 
            {
#ifdef _WIN32
                extensions.push_back(criticalExtension);
#else
                extensions.push_back(criticalExtension);
#endif
            }
        }

        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        createInfo.ppEnabledExtensionNames = extensions.data();

        VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
        if (enableValidationLayers) 
        {
            createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
            createInfo.ppEnabledLayerNames = validationLayers.data();

            populateDebugMessengerCreateInfo(debugCreateInfo);
            createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT *) &debugCreateInfo;
        } 
        else 
        {
            createInfo.enabledLayerCount = 0;

            createInfo.pNext = nullptr;
        }

        if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) 
        {
            RBLOG_FATAL("failed to create Vulkan instance!");
            throw std::runtime_error("failed to create instance!");
        }
        std::cout << "RBDevice::createInstance()" << std::endl;
        RBLOG_INFO("RBDevice::createInstance()");
#endif
    }
}

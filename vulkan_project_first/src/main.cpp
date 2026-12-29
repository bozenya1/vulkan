#if defined (__INTELLISENSE__) || !defined (USE_CPP20_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif
#include <GLFW/glfw3.h>

#include "include/glfw_guard.hpp"

#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <algorithm>

const uint32_t WIDTH = 800, HEIGHT = 600;

const std::vector<char const*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

class HelloTriangleApplication {
public:
    void run() {
        initWindow();
        initVulkan();
        mainLoop();
        cleanup();
    };
private:
    GlfwGuard glfwGuard;
    GLFWwindow* window = nullptr;

    vk::raii::Context context;
    vk::raii::Instance instance = nullptr;
    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
    vk::raii::PhysicalDevice physicalDevice = nullptr;
    void initWindow() {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan Window", nullptr, nullptr);
    }

    void initVulkan() {
        createInstance();
        setupDebugMessenger();
        pickPhysicalDevice();
    }

    void mainLoop() {
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
        }
    }

    void cleanup() {
        //cleanup
    }
    void createInstance() {
        constexpr vk::ApplicationInfo appInfo{
            .pApplicationName     = "Hello Triangle",
            .applicationVersion   = VK_MAKE_VERSION( 0, 0, 1 ),
            .pEngineName          = "No Engine",
            .engineVersion        = VK_MAKE_VERSION( 0, 0, 1 ),
            .apiVersion           = vk::ApiVersion14};

        std::vector<char const*> requiredLayers;
        if (enableValidationLayers) {
            requiredLayers.assign(validationLayers.begin(), validationLayers.end());
        }
        auto layerProperties = context.enumerateInstanceLayerProperties();
        auto unsupportedLayerIt = std::ranges::find_if(requiredLayers,
                                                        [&layerProperties](auto const &requiredLayer)
                                                                { return std::ranges::none_of(layerProperties,
                                                                                                [requiredLayer](auto const &layerProperty){ return strcmp(layerProperty.layerName, requiredLayer) == 0; });
                                                                });
        if (unsupportedLayerIt != requiredLayers.end()) {
            throw std::runtime_error("Required Layer not supported: " + std::string(*unsupportedLayerIt));
        }
        auto requiredExtensions = getRequiredIntanceExtensions();
        auto extensionsProperties = context.enumerateInstanceExtensionProperties();

        auto unsupportedPropertyIt =
            std::ranges::find_if(requiredExtensions,
                [&extensionsProperties]( auto const &requiredExtension){ return std::ranges::none_of(extensionsProperties,
                                                                                                        [&requiredExtension]( auto const &extensionProperty){ return strcmp(extensionProperty.extensionName, requiredExtension) == 0;});
        });
        if (unsupportedPropertyIt != requiredExtensions.end()) {
            throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
        }

        vk::InstanceCreateInfo createInfo{
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
            .ppEnabledLayerNames = requiredLayers.data(),
            .enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
            .ppEnabledExtensionNames = requiredExtensions.data()};
        instance = vk::raii::Instance(context, createInfo);
    }
    std::vector<const char*> getRequiredIntanceExtensions(){
        uint32_t glfwExtensionsCount = 0;
        auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionsCount);

        std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionsCount);
        if (enableValidationLayers)
        {
            extensions.push_back(vk::EXTDebugUtilsExtensionName);
        }
        return extensions;
    }
    static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(  vk::DebugUtilsMessageSeverityFlagBitsEXT        severity,
                                                            vk::DebugUtilsMessageTypeFlagsEXT               type,
                                                            const vk::DebugUtilsMessengerCallbackDataEXT *  pCallbackData,
                                                            void *                                          pUserData) {
        if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError || severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
        {
            std::cerr << "Validation layer type " << vk::to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
        }

        return vk::False;
    }
    void setupDebugMessenger() {
        if (!enableValidationLayers) return;

        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eError |
                                                            vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning);

        vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                                                                vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                                                                    vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance);
        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{  .messageSeverity    =   severityFlags,
                                                                                .messageType        =   messageTypeFlags,
                                                                                .pfnUserCallback    =   &debugCallback};
        debugMessenger = instance.createDebugUtilsMessengerEXT( debugUtilsMessengerCreateInfoEXT );

    }
    void pickPhysicalDevice() {
        auto physicalDevices = instance.enumeratePhysicalDevices();
        if (physicalDevices.empty()) {
            throw std::runtime_error("failed to find GPUs with Vulkan support");
        }
    }
    bool isDeviceSuitable(vk::raii::PhysicalDevice const & physicalDevice) {
        bool supportVulkan1_3 = physicalDevice.getProperties().apiVersion >= vk::ApiVersion13;

        auto queueFamilies = physicalDevice.getQueueFamilyProperties();
        bool supportGraphics =
            std::ranges::any_of(queueFamilies, [](auto const &qfp){ return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics);});

        auto deviceProperties = physicalDevice.getProperties();
        auto deviceFeatures = physicalDevice.getFeatures();
        if (deviceProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu && deviceFeatures.geometryShader) {
            return true;
        }
        return false;
    }
};

int main() {
    try {
        HelloTriangleApplication app;
        app.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
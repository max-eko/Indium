#include "render/platform/vulkan/VkRenderContextImpl.h"

#include <vulkan/vulkan_raii.hpp>

#include <vector>

#include "logger/Logger.h"

VkRenderContextImpl::VkRenderContextImpl(IRenderSurface& renderSurface) : m_RenderSurface(renderSurface), m_DebugMessenger(nullptr)
{
  // Define standard information about the app
  // NOTE: The version provided here is inaccurate and will always be 1.0.0
  vk::ApplicationInfo appInfo{};
  appInfo.setPApplicationName(renderSurface.getName().c_str())
       .setApplicationVersion(VK_MAKE_VERSION(1, 0, 0))
       .setPEngineName("Indium")
       .setEngineVersion(VK_MAKE_VERSION(1, 0, 0))
       .setApiVersion(vk::ApiVersion14);



  // Define an InstanceCreateInfo to create an instance
  vk::InstanceCreateInfo createInfo{};
  createInfo.setPApplicationInfo(&appInfo)
    .setEnabledExtensionCount(extensionCount)
    .setPEnabledExtensionNames(enabledExtensions);

  checkForValidationLayers();

  // Create the instance
  m_NativeInstance = vk::raii::Instance(m_NativeContext, createInfo);

  setupDebugMessenger();
}

void VkRenderContextImpl::setupDebugMessenger()
{
  if (!enableValidationLayers) return;
  // Setup relevant info for debug messenger
  vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                                      vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
  vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
          vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
  // Specify create info w/ proper values
  vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{};
  debugUtilsMessengerCreateInfoEXT.messageSeverity = severityFlags;
  debugUtilsMessengerCreateInfoEXT.messageType = messageTypeFlags;
  debugUtilsMessengerCreateInfoEXT.pfnUserCallback = &debugCallback;
  // Create debug messenger
  m_DebugMessenger = m_NativeInstance.createDebugUtilsMessengerEXT( debugUtilsMessengerCreateInfoEXT );
}

void VkRenderContextImpl::checkForValidationLayers() const
{
  // Get the required layers
  std::vector<char const*> requiredLayers;
  if (enableValidationLayers)
  {
    requiredLayers.assign(m_ValidationLayers.begin(), m_ValidationLayers.end());
  }

  // Check if the required layers are supported by the Vulkan implementation.
  std::vector<vk::LayerProperties> layerProperties = m_NativeContext.enumerateInstanceLayerProperties();
  std::ranges::borrowed_iterator_t<std::vector<const char*>&>  unsupportedLayerIt = std::ranges::find_if(requiredLayers,
  [&layerProperties](auto const &requiredLayer) {
    return std::ranges::none_of(layerProperties,
      [requiredLayer](auto const &layerProperty) { return strcmp(layerProperty.layerName, requiredLayer) == 0; });
  });
  if (unsupportedLayerIt != requiredLayers.end())
  {
    throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
  }
}

void VkRenderContextImpl::getRequiredExtensions()
{
  // Get the necessary extensions
  extensionCount = 0;
  const char** extensions = m_RenderSurface.getVulkanExtensions(&extensionCount);
  // Check if these extensions are supported
  auto extensionProperties = m_NativeContext.enumerateInstanceExtensionProperties();
  for (uint32_t i = 0; i < extensionCount; ++i)
  {
    if (std::ranges::none_of(extensionProperties,
    [extension = extensions[i]](auto const& extensionProperty)
    { return strcmp(extensionProperty.extensionName, extension) == 0; }))
    {
      throw std::runtime_error("Required Vulkan extension not supported: " + std::string(extensions[i]));
    }
  }
  // Convert the extensions list to a vector
  enabledExtensions = std::vector(
    extensions, extensions + extensionCount
  );
}

VKAPI_ATTR vk::Bool32 VKAPI_CALL VkRenderContextImpl::debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity, vk::DebugUtilsMessageTypeFlagsEXT type, const vk::DebugUtilsMessengerCallbackDataEXT * pCallbackData, void* pUserData)
{
  if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning || severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError)
  {
    logger::log("Validation layer: type " + vk::to_string(type) + " msg " + pCallbackData->pMessage, Status::ERR);
  }
  return vk::False;
}
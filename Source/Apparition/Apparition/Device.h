#pragma once

#include "Core.h"
#include "BasicTypes/FunctionRef.hpp"
#include "Apparition/ApparitionAPI.hpp"
#include "Apparition/ApparitionCore.h"

struct VkPhysicalDeviceFeatures;
struct VkDeviceQueueCreateInfo;
struct VkQueueFamilyProperties;
struct VkDevice_T;
typedef struct VkDevice_T* VkDevice;

enum class AptnQueueType
{
	Graphics,
	Compute,
	Transfer
};

struct AptnQueueCreationParams
{
	AptnQueueType queueType = AptnQueueType::Graphics;
	f32 priority = 1.f;
};

// ONLY SUPPORTS DISCRETE GPUS CURRENTLY. WILL CHANGE TO PRIORITIZING DISCRETE
// ONLY SUPPORTS DEVICE THAT WILL PRESENT
// DEVICE CREATION CALLBACK ALLOWS CUSTOM DEVICE OPTIONS
struct AptnDeviceCreationParams
{
	// Optional callback to set custom features on your device
	FunctionRef<void
		(const VkPhysicalDeviceFeatures& /*supportedFeatures*/, 
		 VkPhysicalDeviceFeatures& /*enabledDeviceFeatures*/)> featureSetupCallback;
	// Optional callback to allow for custom queue setup by user
	ArrayView<const AptnQueueCreationParams> queueCreationParams;
};

HANDLE_TYPE(AptnDevice)

// ---- Device Functionality ----

// No need to expose Vulkan Instance creation, will check upon creation of a device
namespace Apparition
{
NODISCARD APPARITION_API AptnDevice CreateDevice(const AptnDeviceCreationParams& params);
APPARITION_API void DestroyDevice(AptnDevice deviceHandle);

// Need to figure out how best to handle this behavior. Template could work, but at some point, the handle will need to be translated to 
// VkObjectType enum
//APPARITION_API void NameAptnObject(AptnDevice device, T aptnObject);
}
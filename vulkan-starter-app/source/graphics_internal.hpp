#pragma once

#include <expected>
#include <string>
#include <memory>
#include <algorithm>
#include <span>
#include <cstring>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include <cstdint>
#include <array>
#include <vector>
#include <memory>
#include <utility>

#include <vulkan/vulkan_core.h>

#include <vk_mem_alloc.h>

struct GLFWwindow;

namespace graphics::internal {

constexpr float FAR = 100;
constexpr float NEAR = 0.1;

constexpr float LEFT = -100;
constexpr float RIGHT = 100;

constexpr float TOP = -100;
constexpr float BOTTOM = 100;

constexpr float FOV_Y = 45.0f;
constexpr float ASPECT = 16.0f/9.0f;

extern bool is_perspective;

struct PointLight {
    alignas(16) glm::vec3 position;
    alignas(16) glm::vec3 color;
    float intensity;
};

struct ProjectorLight {
    alignas(16) glm::vec3 position;
    alignas(16) glm::vec3 direction;
    alignas(16) glm::vec3 color;
    float intensity;
    float angle;
    float outer_angle;
};

struct Material {
    alignas(16) glm::vec3 specular;
    float shiny;
};

struct Vertex {
	glm::vec3 position;
	glm::vec3 norm;
	glm::vec2 uv;
};

struct FrameUniform {
	glm::mat4 view;
	glm::mat4 perspective;
	glm::mat4 light_vp;
	alignas(16) glm::vec3 camera_pos;
	alignas(16) glm::vec3 direction_light;
	alignas(16) glm::vec3 color_light;
    float ambient;
};

struct ObjectUnifrom {
	glm::mat4 model;
	alignas(16) glm::vec3 color_multiply;
    alignas(16) Material material;
};

struct SamplingPush {
	float nontrivial;
	float time;
};

struct TextureData {
	VkImage image = VK_NULL_HANDLE;
	VmaAllocation alloc = nullptr;
	VkImageView view = VK_NULL_HANDLE;
	VkExtent2D extent{};
};

class Camera {
public:
	static bool is_persp;
	Camera(float speed, float sensitivity, 
	       const glm::vec3& initial_pos = glm::vec3{0.0f, 0.0f, 0.0f},
	       float pitch_down_deg = 0.0f) noexcept;

	glm::mat4 getView() const noexcept;	

	void updateAngles(float dx, float dy) noexcept;
	void updatePos(glm::vec3 move, float dt) noexcept;
	const glm::vec3& getPos() const noexcept;

	glm::vec3 forward() const noexcept;
	glm::vec3 up() const noexcept;
	glm::vec3 right() const noexcept;
	glm::mat4 getOrthoOrPerspective() const;

	glm::mat4 getOrtho() const;
	glm::mat4 getPerspective() const;
private:
	glm::vec3 pos{0};
	glm::quat orientation{1, 0, 0, 0};

	static constexpr float pitch_limit = glm::radians(89.0f);
	float move_speed;
	float sensitivity;
};

class Pyramid;

class VertexIndexStorage {
public:
	static void registerFigure(Pyramid& pyramid);
	static void assembleBuffers() noexcept;
	static const std::vector<Vertex>& vertexData() noexcept;
	static const std::vector<uint32_t>& indexData() noexcept;
	static const std::vector<Pyramid*>& objectsData() noexcept;

private:
	static std::vector<Vertex> vertex_data;
	static std::vector<uint32_t> index_data;
	static std::vector<Pyramid*> objects;
};

class Pyramid {
public:
	Pyramid(const std::array<glm::vec3, 4>& vertcies, const Material& material, float uv_scale = 1.0f); 

	const std::array<Vertex, 12>& getVertex() const noexcept;
	const std::array<uint32_t, 12>& getIndex() const noexcept;

	void setAngles(const glm::vec3& new_angles) noexcept;
	void setPos(const glm::vec3& new_pos) noexcept;
	void setDeformation(const glm::vec3& deformation) noexcept;	
	void setColorMultipiles(const glm::vec3& mult) noexcept;
	void setTextureIndex(uint32_t index) noexcept;
	void setNonTrivialSampling(bool enable) noexcept;

	const glm::vec3& getAngles() const noexcept;
	const glm::vec3& getPos() const noexcept;
	const glm::vec3& getDeformation() const noexcept;	

	const glm::vec3& getColorMultiplier() const noexcept;	
	uint32_t getTextureIndex() const noexcept;
	bool isNonTrivialSampling() const noexcept;

	glm::mat4 getModel() const;

    Material& getMaterial() noexcept;

private:
	glm::mat4 getRotationMatrix() const;
	glm::mat4 getPositionMatrix() const;
	glm::mat4 getDeformationMatrix() const;

	glm::vec3 center_;
	glm::vec3 angles_{0, 0, 0};
	glm::vec3 deformation_{1, 1, 1};
	glm::vec3 color_multiply_{1.0f, 1.0f, 1.0f};
    Material material_;
	uint32_t texture_index_ = 0;
	bool nontrivial_sampling_ = false;
	float uv_scale_ = 1.0f;
	std::array<Vertex, 12> verticies_;
	std::array<uint32_t, 12> indexes_;
};

struct Context {
	VkPhysicalDevice physical_device;
	VkDevice device;

	VmaAllocator allocator;

	VkQueue graphics_queue;
	uint32_t graphics_queue_index;

	VkFormat swapchain_format;
	VkExtent2D swapchain_extent;

	VkRenderPass render_pass;
	VkPipeline pipeline;
	VkPipelineLayout pipeline_layout;
	VkBuffer vertex_buffer;
	VkBuffer index_buffer;

	Camera cam{7.0f, 0.004, glm::vec3{0.0f, 6.0f, 24.0f}, 16.0f};

	glm::vec3 direction_light{-0.3f, -1.0f, -0.5f};
	glm::vec3 color_light{1.0f, 1.0f, 1.0f};
    float ambient = 0.3f;

	float sun_ortho_half_width = 120.0f;
	float sun_ortho_half_height = 120.0f;
	float sun_distance = 100.0f;
	float sun_depth_half_range = 200.0f;
	float depth_bias_constant = 5.0f;
	float depth_bias_slope = 3.0f;
};

struct FrameData {
	VkFramebuffer framebuffer;
	VkCommandBuffer command_buffer;
};

enum class BufferType: std::size_t {
	Uniform = 0,
	Storage = 1,
	UniformDynamic = 2
};



namespace {
inline constexpr std::array descriptor_type_for{
    VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
    VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
    VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
};

inline constexpr std::array buffer_usage_for{
    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
};

}

template <BufferType type>
class BufferStorage {
	static constexpr std::size_t IDX = static_cast<std::size_t>(type);

public:
    static constexpr VkDescriptorType desc_type =
        descriptor_type_for[IDX];

    static constexpr VkBufferUsageFlags usage =
        buffer_usage_for[IDX]
        | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    BufferStorage() = default;
    BufferStorage(const BufferStorage&) = delete;
    BufferStorage& operator=(const BufferStorage&) = delete;

    BufferStorage(BufferStorage&& o) noexcept { 
		moveFrom(std::move(o)); 
	}
    BufferStorage& operator=(BufferStorage&& o) noexcept {
        if (this != &o) { 
			destroy(); 
			moveFrom(std::move(o)); 
		}
        return *this;
    }
    
    ~BufferStorage() { 
		destroy(); 
	}

    static std::expected<VkDescriptorSetLayout, std::string>
    createLayout(VkDevice device) {
        VkDescriptorSetLayoutBinding b{
            .binding = 0,
            .descriptorType = desc_type,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        };
        VkDescriptorSetLayoutCreateInfo info{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .bindingCount = 1,
            .pBindings = &b,
        };
        VkDescriptorSetLayout layout = VK_NULL_HANDLE;
        if (vkCreateDescriptorSetLayout(device, &info, nullptr, &layout) != VK_SUCCESS) {
            return std::unexpected("Couldn't create desc set layout");
        }
        return layout;
    }

    static std::expected<BufferStorage, std::string>
    create(VkDevice device, VmaAllocator allocator, VkDescriptorSet desc_set,
           VkDeviceSize size, uint32_t binding)
    {
        size = (size + 0xf) & ~0xf;

        BufferStorage h;
        h.device_ = device;
        h.allocator_ = allocator;
        h.size_ = size;

        const VkBufferCreateInfo buf_info = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };
        const VmaAllocationCreateInfo alloc_info = {
            .flags = VMA_ALLOCATION_CREATE_MAPPED_BIT
        			| VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO,
        };

        VmaAllocationInfo vma_info{};
        if (vmaCreateBuffer(allocator, &buf_info, &alloc_info, &h.buffer_, &h.alloc_, &vma_info) != VK_SUCCESS) {
            return std::unexpected("Couldn't create buffer");
        }
        h.data_ = reinterpret_cast<std::byte*>(vma_info.pMappedData);
        h.desc_set_ = desc_set;
        /*
        const VkDescriptorSetAllocateInfo set_alloc = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = h.desc_pool_,
            .descriptorSetCount = 1,
            .pSetLayouts = &h.desc_set_layout_,
        };
        if (vkAllocateDescriptorSets(device, &set_alloc, &h.desc_set_) != VK_SUCCESS) {
            h.destroy();
            return std::unexpected("Couldn't allocate descriptor set");
        }
        */

        const VkDescriptorBufferInfo buf_desc = {
            .buffer = h.buffer_,
            .offset = 0,
            .range  = size,
        };
        const VkWriteDescriptorSet write = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet  = h.desc_set_,
            .dstBinding = binding,
            .descriptorCount = 1,
            .descriptorType = desc_type,
            .pBufferInfo = &buf_desc,
        };
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);

        return h;
    }

    VkBuffer buffer() const noexcept { 
		return buffer_; 
	}

    VmaAllocation alloc() const noexcept { 
		return alloc_; 
	}

    VkDeviceSize size() const noexcept { 
		return size_; 
	}

    VkDescriptorSet descriptorSet() const noexcept { 
		return desc_set_; 
	}

    VkDescriptorSetLayout descriptorSetLayout() const noexcept { 
		return desc_set_layout_; 
	}

    bool isMapped() const noexcept { 
		return data_ != nullptr; 
	}

    std::byte* raw() noexcept { 
        return data_; 
    }
    const std::byte* raw() const noexcept { 
        return data_; 
    }

    void flush(VkDeviceSize offset = 0, VkDeviceSize sz = VK_WHOLE_SIZE) {
        if (alloc_) {
			vmaFlushAllocation(allocator_, alloc_, offset, sz);
		}
    }

    void destroy() noexcept {
        if (buffer_ != VK_NULL_HANDLE) {
            vmaDestroyBuffer(allocator_, buffer_, alloc_);
        }
        buffer_ = VK_NULL_HANDLE;
        alloc_ = nullptr;
        data_ = nullptr;
        desc_set_ = VK_NULL_HANDLE;
        desc_set_layout_ = VK_NULL_HANDLE;
        desc_pool_ = VK_NULL_HANDLE;
        device_ = VK_NULL_HANDLE;
        allocator_ = nullptr;
        size_ = 0;
    }

private:
    void moveFrom(BufferStorage&& o) noexcept {
        buffer_ = std::exchange(o.buffer_, VK_NULL_HANDLE);
        alloc_ = std::exchange(o.alloc_, nullptr);
        desc_set_ = std::exchange(o.desc_set_, VK_NULL_HANDLE);
        desc_set_layout_ = std::exchange(o.desc_set_layout_, VK_NULL_HANDLE);
        desc_pool_ = std::exchange(o.desc_pool_, VK_NULL_HANDLE);
        data_ = std::exchange(o.data_, nullptr);
        device_ = std::exchange(o.device_, VK_NULL_HANDLE);
        allocator_ = std::exchange(o.allocator_, nullptr);
        size_= std::exchange(o.size_, 0);
    }

    VkBuffer buffer_ = VK_NULL_HANDLE;
    VmaAllocation alloc_ = nullptr;
    VkDescriptorSet desc_set_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout desc_set_layout_ = VK_NULL_HANDLE;
    VkDescriptorPool desc_pool_ = VK_NULL_HANDLE;
    std::byte* data_ = nullptr;
    VmaAllocator allocator_ = nullptr;
    VkDevice device_ = VK_NULL_HANDLE;
    VkDeviceSize size_ = 0;
};

template<typename T, BufferType type = BufferType::Uniform>
class BufferHandle : BufferStorage<type>{
using Base = BufferStorage<type>;
public:
	using Base::createLayout;
    using Base::buffer;
    using Base::alloc;
    using Base::size;
    using Base::raw;
    using Base::descriptorSet;
    using Base::descriptorSetLayout;
    using Base::isMapped;
    using Base::flush;
    using Base::destroy;

	BufferHandle() = default;
    BufferHandle(BufferHandle&&) noexcept = default;
    BufferHandle& operator=(BufferHandle&&) noexcept = default;
    BufferHandle(const BufferHandle&) = delete;
    BufferHandle& operator=(const BufferHandle&) = delete;
    ~BufferHandle() = default;

	static std::expected<BufferHandle, std::string>
    createBuffer(VkDevice device, VmaAllocator allocator, VkDescriptorSet set, uint32_t binding)
    {
        auto base = Base::create(device, allocator, set, sizeof(T), binding);
        if (!base) return std::unexpected(base.error());

        BufferHandle h;
        static_cast<Base&>(h) = std::move(*base);
        return h;
    }

	T* data() noexcept { 
		return reinterpret_cast<T*>(this->raw()); 
	}
    const T* data() const noexcept { 
		return reinterpret_cast<const T*>(this->raw()); 
	}

    T& operator*() noexcept { 
		return *data(); 
	}
    const T& operator*()  const noexcept { 
		return *data(); 
	}
    T* operator->() noexcept { 
		return data(); 
	}
    const T* operator->() const noexcept { 
		return data(); 
	}

private:

};

template <typename T, BufferType type = BufferType::Storage>
class ArrayBuffer : BufferStorage<type>{
using Base = BufferStorage<type>;
public:
    using Base::createLayout;
    using Base::buffer;
    using Base::alloc;
    using Base::size;
    using Base::raw;
    using Base::descriptorSet;
    using Base::descriptorSetLayout;
    using Base::isMapped;
    using Base::flush;
    using Base::destroy;

	static constexpr uint32_t header_size = alignof(T);

	ArrayBuffer() = default;
    ArrayBuffer(ArrayBuffer&&) noexcept= default;
    ArrayBuffer& operator=(ArrayBuffer&&) noexcept = default;
    ArrayBuffer(const ArrayBuffer&) = delete;
    ArrayBuffer& operator=(const ArrayBuffer&) = delete;
    ~ArrayBuffer() = default;

	static std::expected<ArrayBuffer, std::string>
    createBuffer(
        VkDevice device, 
        VmaAllocator allocator, 
        VkDescriptorSet set,
        uint32_t count,
        uint32_t binding
    ) {
        auto base = Base::create(device, allocator, set, VkDeviceSize(sizeof(T)) * count + header_size, binding);
        if (!base) return std::unexpected(base.error());

        ArrayBuffer h;
        h.capacity_ = count;
        static_cast<Base&>(h) = std::move(*base);
        h.getSize() = 0;
        return h;
    }

	T* data() noexcept { 
		return reinterpret_cast<T*>(this->raw() + header_size); 
	}
    const T* data() const noexcept { 
		return reinterpret_cast<const T*>(this->raw() + header_size); 
	}

    T& operator[](std::size_t i) noexcept { 
		return data()[i]; 
	}
    const T& operator[](std::size_t i) const noexcept { 
		return data()[i]; 
	}

    uint32_t count() const noexcept { 
		return getSize(); 
	}

    T* begin() noexcept { 
		return data(); 
	}
    T* end() noexcept { 
		return data() + getSize(); 
	}
    const T* begin() const noexcept { 
		return data(); 
	}
    const T* end() const noexcept { 
		return data() + getSize(); 
	}

    bool pushBack(const T& val) {
        if (getSize() >= capacity_) {
            return false;
        }
        std::construct_at(end(), val);
        ++getSize();
        flush();
        return true;
    }

    bool popBack() {
        if (getSize() == 0) {
            return false;
        }
        std::destroy_at(end() - 1);
        --getSize();
        flush();
        return true;
    }

    bool popAt(std::size_t i) {
        if (getSize() == 0) {
            return false;
        }
        getSize()--;

        std::shift_left(begin() + i , end(), 1);
        return true;
    }

private:
    uint32_t capacity_;
    uint32_t& getSize() noexcept {
        return *reinterpret_cast<uint32_t*>(this->raw());
    }

    uint32_t getSize() const noexcept {
        return *reinterpret_cast<const uint32_t*>(this->raw());
    }

};

template <typename T, BufferType type = BufferType::UniformDynamic>
class DynamicBuffer : BufferStorage<type>{
using Base = BufferStorage<type>;
public:
    using Base::createLayout;
    using Base::buffer;
    using Base::alloc;
    using Base::size;
    using Base::raw;
    using Base::descriptorSet;
    using Base::descriptorSetLayout;
    using Base::isMapped;
    using Base::flush;
    using Base::destroy;

    DynamicBuffer() = default;
    DynamicBuffer(DynamicBuffer&&) noexcept = default;
    DynamicBuffer& operator=(DynamicBuffer&&) noexcept = default;
    DynamicBuffer(const DynamicBuffer&) = delete;
    DynamicBuffer& operator=(const DynamicBuffer&) = delete;
    ~DynamicBuffer() = default;

	static std::expected<DynamicBuffer, std::string>
    createBuffer(VkDevice device, VmaAllocator allocator, VkDescriptorSet set,
                 uint32_t max_count, uint32_t binding, VkDeviceSize stride)
    {
        auto base = Base::create(device, allocator, set, stride * max_count, binding);
        if (!base) return std::unexpected(base.error());

        DynamicBuffer h;
        h.stride_ = stride;
        static_cast<Base&>(h) = std::move(*base);

        const VkDescriptorBufferInfo buf_desc = {
            .buffer = h.buffer(),
            .offset = 0,
            .range  = stride,
        };
        const VkWriteDescriptorSet write = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet  = h.descriptorSet(),
            .dstBinding = binding,
            .descriptorCount = 1,
            .descriptorType = Base::desc_type,
            .pBufferInfo = &buf_desc,
        };
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);

        return h;
    }

    T& operator[](uint32_t i) noexcept {
        return *reinterpret_cast<T*>(this->raw() + stride_ * i);
    }
    const T& operator[](uint32_t i) const noexcept {
        return *reinterpret_cast<const T*>(this->raw() + stride_ * i);
    }

    VkDeviceSize stride() const noexcept {
        return stride_;
    }

private:
    VkDeviceSize stride_ = 0;

};

class StagingBuffer {
public:
	StagingBuffer() = default;
	StagingBuffer(const StagingBuffer&) = delete;
	StagingBuffer& operator=(const StagingBuffer&) = delete;
	StagingBuffer(StagingBuffer&& o) noexcept { moveFrom(std::move(o)); }
	StagingBuffer& operator=(StagingBuffer&& o) noexcept {
		if (this != &o) {
			destroy();
			moveFrom(std::move(o));
		}
		return *this;
	}
	~StagingBuffer() { destroy(); }

	static std::expected<StagingBuffer, std::string>
	create(VkDevice device, VmaAllocator allocator, VkDeviceSize capacity) {
		StagingBuffer h;
		h.device_ = device;
		h.allocator_ = allocator;
		h.capacity_ = capacity;

		const VkBufferCreateInfo buf_info = {
			.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
			.size = capacity,
			.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		};
		const VmaAllocationCreateInfo alloc_info = {
			.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT
					| VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
			.usage = VMA_MEMORY_USAGE_AUTO,
		};

		VmaAllocationInfo vma_info{};
		if (vmaCreateBuffer(allocator, &buf_info, &alloc_info, &h.buffer_, &h.alloc_, &vma_info) != VK_SUCCESS) {
			return std::unexpected("Couldn't create staging buffer");
		}
		h.data_ = reinterpret_cast<std::byte*>(vma_info.pMappedData);

		return h;
	}

	template <typename T>
	std::expected<VkDeviceSize, std::string>
	push(std::span<T> data) {
		return pushBytes(data.data(), data.size_bytes(), alignof(T));
	}

	VkBuffer buffer() const noexcept { return buffer_; }
	VkDeviceSize capacity() const noexcept { return capacity_; }

	void destroy() noexcept {
		if (buffer_ != VK_NULL_HANDLE) {
			vmaDestroyBuffer(allocator_, buffer_, alloc_);
		}
		buffer_ = VK_NULL_HANDLE;
		alloc_ = nullptr;
		data_ = nullptr;
		capacity_ = 0;
		offset_ = 0;
		device_ = VK_NULL_HANDLE;
		allocator_ = nullptr;
	}

private:
	std::expected<VkDeviceSize, std::string>
	pushBytes(const void* data, VkDeviceSize size, VkDeviceSize alignment) {
		alignment = std::max<VkDeviceSize>(alignment, 4);
		const VkDeviceSize start = (offset_ + alignment - 1) & ~(alignment - 1);

		if (start + size > capacity_) {
			return std::unexpected("Staging buffer overflow");
		}

		std::memcpy(data_ + start, data, size);
		offset_ = start + size;

		return start;
	}

	void moveFrom(StagingBuffer&& o) noexcept {
		buffer_ = std::exchange(o.buffer_, VK_NULL_HANDLE);
		alloc_ = std::exchange(o.alloc_, nullptr);
		data_ = std::exchange(o.data_, nullptr);
		capacity_ = std::exchange(o.capacity_, 0);
		offset_ = std::exchange(o.offset_, 0);
		device_ = std::exchange(o.device_, VK_NULL_HANDLE);
		allocator_ = std::exchange(o.allocator_, nullptr);
	}

	VkBuffer buffer_ = VK_NULL_HANDLE;
	VmaAllocation alloc_ = nullptr;
	std::byte* data_ = nullptr;
	VkDeviceSize capacity_ = 0;
	VkDeviceSize offset_ = 0;
	VkDevice device_ = VK_NULL_HANDLE;
	VmaAllocator allocator_ = nullptr;
};

class BufferRegistry {
public:
	template<typename T, BufferType type>
	static void registerBuffer(BufferHandle<T, type>& buffer) {
		buffers_.push_back(std::make_unique<BufferHandleErasure<T, type>>(buffer));	
	}

	template<typename T, BufferType type>
	static void registerBuffer(ArrayBuffer<T, type>& buffer) {
		buffers_.push_back(std::make_unique<ArrayBufferErasure<T, type>>(buffer));	
	}

	template<typename T, BufferType type>
	static void registerBuffer(DynamicBuffer<T, type>& buffer) {
		buffers_.push_back(std::make_unique<DynamicBufferErasure<T, type>>(buffer));	
	}

	static void destroy() {
		for(std::unique_ptr<TypeErasureBase>& ptr: buffers_) {
			ptr->destroy();
		}
		buffers_.clear();
	}
	
	static std::vector<VkDescriptorSetLayout> allLayouts() {
		std::vector<VkDescriptorSetLayout> result;
		result.reserve(buffers_.size());
		for (auto& p : buffers_) result.push_back(p->descSetLayout());
		return result;
	}

private:
	class TypeErasureBase {
	public:
		virtual void destroy() = 0;
		virtual VkDescriptorSetLayout descSetLayout() const noexcept = 0;

		virtual ~TypeErasureBase() = default;
	};

	template<typename T, BufferType type>
	class BufferHandleErasure: public TypeErasureBase {
	public:
		BufferHandleErasure(BufferHandle<T, type>& handle): handle_(handle) {}
		virtual void destroy() final {
			handle_.destroy();
		}
		VkDescriptorSetLayout descSetLayout() const noexcept final {
			return handle_.descriptorSetLayout();
		}
		BufferHandle<T>& handle() {
			return handle_;
		}
	private:
		BufferHandle<T, type>& handle_;
	};

	template<typename T, BufferType type>
	class ArrayBufferErasure: public TypeErasureBase {
	public:
		ArrayBufferErasure(ArrayBuffer<T, type>& handle): handle_(handle) {}
		virtual void destroy() final {
			handle_.destroy();
		}
		VkDescriptorSetLayout descSetLayout() const noexcept final {
			return handle_.descriptorSetLayout();
		}
		ArrayBuffer<T>& handle() {
			return handle_;
		}
	private:
		ArrayBuffer<T, type>& handle_;
	};

	template<typename T, BufferType type>
	class DynamicBufferErasure: public TypeErasureBase {
	public:
		DynamicBufferErasure(DynamicBuffer<T, type>& handle): handle_(handle) {}
		virtual void destroy() final {
			handle_.destroy();
		}
		VkDescriptorSetLayout descSetLayout() const noexcept final {
			return handle_.descriptorSetLayout();
		}
	private:
		DynamicBuffer<T, type>& handle_;
	};

	static std::vector<std::unique_ptr<TypeErasureBase>> buffers_;

};



extern Context context;

void updateGlobalUniformBuffers();

void drawAllObjects(const FrameData& fd, double time);
void drawShadowPass(const FrameData& fd);

bool initialize(GLFWwindow* const window);
void shutdown();

void resize(uint32_t width, uint32_t height);

ArrayBuffer<PointLight>& getPointBuffer();
ArrayBuffer<ProjectorLight>& getProjBuffer();
const std::vector<std::string>& getTextureNames() noexcept;

FrameData prepare();
void submitAndPresent();

void registerPyramid(const Pyramid& pir) noexcept; 

} // namespace graphics::internal
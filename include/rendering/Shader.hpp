#pragma once

#include <array>
#include <filesystem>
#include <string>

namespace vortex2d {

class Shader {
public:
    Shader() = default;
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;
    ~Shader();

    void loadFromFiles(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
    void use() const;

    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, float x, float y) const;
    void setVec3(const std::string& name, float x, float y, float z) const;
    void setMat4(const std::string& name, const std::array<float, 16>& value) const;

    [[nodiscard]] unsigned int id() const noexcept { return program_; }
    [[nodiscard]] bool valid() const noexcept { return program_ != 0; }

private:
    void destroy() noexcept;
    [[nodiscard]] static std::string readTextFile(const std::filesystem::path& path);
    [[nodiscard]] static unsigned int compile(unsigned int shaderType,
                                              const std::string& source,
                                              const std::filesystem::path& path);
    [[nodiscard]] int uniformLocation(const std::string& name) const;

    unsigned int program_{0};
};

} // namespace vortex2d

#include "engine/rendering/ShaderProgramme.h"

#include <cctype>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <vector>

#include "engine/sys/XftlResources.h"

namespace xftl::rendering {

ShaderProgramme::ScreenSize ShaderProgramme::SHADER_SCREEN_SIZE;

#ifdef __vita__
bool ShaderProgramme::USE_GLSL_100 = true;
#else
bool ShaderProgramme::USE_GLSL_100 = false;
#endif

namespace {

// Kotlin's String.replace: every occurrence, literally
std::string replaceAll(std::string s, const std::string &from, const std::string &to) {
    for (size_t pos = s.find(from); pos != std::string::npos; pos = s.find(from, pos + to.size()))
        s.replace(pos, from.size(), to);
    return s;
}

// Kotlin's trim(): whitespace (and controls) at both ends
std::string trim(const std::string &s) {
    size_t begin = 0, end = s.size();
    while (begin < end && (unsigned char)s[begin] <= ' ')
        begin++;
    while (end > begin && (unsigned char)s[end - 1] <= ' ')
        end--;
    return s.substr(begin, end - begin);
}

std::string programInfoLog(GLuint handle) {
    GLint length = 0;
    glGetProgramiv(handle, GL_INFO_LOG_LENGTH, &length);
    // IDK if it needs to be null-terminated, so +1 just in case
    std::vector<char> log(size_t(length) + 1, '\0');
    glGetProgramInfoLog(handle, GLsizei(log.size()), nullptr, log.data());
    return log.data();
}

std::string shaderInfoLog(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::vector<char> log(size_t(length) + 1, '\0');
    glGetShaderInfoLog(shader, GLsizei(log.size()), nullptr, log.data());
    return log.data();
}

} // namespace

ShaderProgramme::ShaderProgramme(const std::string &vertPath, const std::string &fragPath) {
    // Absorb any previous errors
    glGetError();

    std::optional<GLuint> vert, frag;
    try {
        vert = createShader(vertPath, GL_VERTEX_SHADER);
        frag = createShader(fragPath, GL_FRAGMENT_SHADER);

        handle_ = glCreateProgram();
        glAttachShader(handle_, *vert);
        glAttachShader(handle_, *frag);
        glLinkProgram(handle_);
        checkError();

        std::string log = programInfoLog(handle_);

        if (!log.empty()) {
            std::printf("Message when linking shader '%s'/'%s':\n", vertPath.c_str(), fragPath.c_str());
            std::printf("%s\n", trim(log).c_str());
        }

        GLint status = 0;
        glGetProgramiv(handle_, GL_LINK_STATUS, &status);
        if (status != 1)
            throw std::runtime_error("Failed to link shader '" + vertPath + "'/'" + fragPath + "'!\n" + trim(log));

        checkError();
    } catch (...) {
        if (vert)
            glDeleteShader(*vert);
        if (frag)
            glDeleteShader(*frag);
        close();
        throw;
    }
    if (vert)
        glDeleteShader(*vert);
    if (frag)
        glDeleteShader(*frag);

    checkError();
}

GLint ShaderProgramme::getAttributeLocation(const std::string &name) const {
    GLint location = glGetAttribLocation(handle_, name.c_str());
    checkError();
    if (location == -1)
        throw std::invalid_argument("Missing attribute location '" + name + "'");
    return location;
}

GLint ShaderProgramme::getUniformLocation(const std::string &name) const {
    GLint location = glGetUniformLocation(handle_, name.c_str());
    checkError();
    // Location may be -1, if the variable isn't used by the programme
    // Just print a warning, since throwing an exception is annoying while
    // writing the shaders, as you have to make sure you always use all
    // the variables.
    if (location == -1)
        std::printf("[WARN] Unknown shader uniform variable '%s'\n", name.c_str());
    return location;
}

GLuint ShaderProgramme::createShader(const std::string &path, GLenum type) {
    std::optional<std::vector<uint8_t>> bytes = sys::XftlResources::open(path);
    if (!bytes)
        throw std::runtime_error("Could not find shader file '" + path + "'");
    std::string text(bytes->begin(), bytes->end());
    std::string content = USE_GLSL_100 ? toGlsl100Shader(text, type) : toGlesShader(text, type);

    GLuint shader = glCreateShader(type);
    const GLchar *source = content.c_str();
    GLint length = GLint(content.size());
    glShaderSource(shader, 1, &source, &length);
    glCompileShader(shader);
    try {
        checkError();

        std::string log = shaderInfoLog(shader);

        if (!log.empty()) {
            std::printf("Message when compiling shader %s:\n", path.c_str());
            std::printf("%s\n", trim(log).c_str());
        }

        GLint status = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
        if (status != 1)
            throw std::runtime_error("Failed to compile shader '" + path + "'!\n" + trim(log));

        checkError();
    } catch (...) {
        // Kotlin leaks it here
        glDeleteShader(shader);
        throw;
    }

    return shader;
}

void ShaderProgramme::close() {
    if (handle_ != 0) {
        glDeleteProgram(handle_);
        handle_ = 0;
    }
}

std::string ShaderProgramme::toGlesShader(const std::string &source, GLenum type) {
    std::string src = source;
    src = replaceAll(src, "#version 330 core", "#version 300 es");
    // After the line above, "#version 330" is only found where it wasn't
    // followed by " core"
    src = replaceAll(src, "#version 330", "#version 300 es");
    // ES3 forbids float==int comparisons (desktop GLSL allows them)
    src = replaceAll(src, "colour.a == 0)", "colour.a == 0.0)");
    if (type == GL_FRAGMENT_SHADER && src.find("precision ") == std::string::npos)
        src = replaceAll(src, "#version 300 es", "#version 300 es\nprecision highp float;\nprecision highp int;");
    return src;
}

namespace {

bool isIdentifierChar(char c) { return std::isalnum((unsigned char)c) || c == '_'; }

// Replaces [from] where it is a whole identifier
std::string replaceWord(const std::string &s, const std::string &from, const std::string &to) {
    std::string out;
    size_t i = 0;
    while (i < s.size()) {
        if (s.compare(i, from.size(), from) == 0 && (i == 0 || !isIdentifierChar(s[i - 1])) &&
            (i + from.size() >= s.size() || !isIdentifierChar(s[i + from.size()]))) {
            out += to;
            i += from.size();
        } else {
            out += s[i++];
        }
    }
    return out;
}

// The line's first word, after any indentation
std::string firstWord(const std::string &line) {
    size_t begin = line.find_first_not_of(" \t");
    if (begin == std::string::npos)
        return "";
    size_t end = begin;
    while (end < line.size() && (isIdentifierChar(line[end]) || line[end] == '#'))
        end++;
    return line.substr(begin, end - begin);
}

} // namespace

std::string ShaderProgramme::toGlsl100Shader(const std::string &source, GLenum type) {
    // ES forbids float==int comparisons, as in toGlesShader
    std::string src = replaceAll(source, "colour.a == 0)", "colour.a == 0.0)");

    bool fragment = type == GL_FRAGMENT_SHADER;
    std::string output; // the fragment shader's output variable
    std::string result;
    size_t pos = 0;
    while (pos < src.size()) {
        size_t end = src.find('\n', pos);
        std::string line = src.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        pos = end == std::string::npos ? src.size() : end + 1;

        std::string word = firstWord(line);
        if (word == "#version")
            continue;
        if (word == "in" || word == "out") {
            size_t at = line.find(word);
            std::string rest = line.substr(at + word.size());
            if (fragment && word == "out") {
                // "out vec4 colour;": its name becomes gl_FragColor below
                size_t nameEnd = rest.find(';');
                size_t nameBegin = rest.find_last_of(" \t", nameEnd);
                output = rest.substr(nameBegin + 1, nameEnd - nameBegin - 1);
                continue;
            }
            line = line.substr(0, at) + (!fragment && word == "in" ? "attribute" : "varying") + rest;
        }
        result += line + "\n";
    }

    if (!output.empty())
        result = replaceWord(result, output, "gl_FragColor");
    result = replaceWord(result, "texture", "texture2D");
    if (fragment && result.find("precision ") == std::string::npos)
        result = "precision highp float;\n" + result;
    return result;
}

void ShaderProgramme::checkError() {
    GLenum err = glGetError();
    if (err == GL_NO_ERROR)
        return;

    throw std::runtime_error("OpenGL error: " + std::to_string(err));
}

} // namespace xftl::rendering

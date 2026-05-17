#ifndef TINYXML2_H
#define TINYXML2_H

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

namespace tinyxml2 {

class XMLNode;
class XMLDocument;
class XMLText;
class XMLComment;
class XMLDeclaration;

class XMLElement {
private:
    XMLNode* _parent;
    std::string _name;
    std::string _value;
    std::vector<std::pair<std::string, std::string>> _attributes;
    std::vector<XMLNode*> _children;
    
public:
    XMLElement(const std::string& name) : _name(name), _parent(nullptr) {}
    ~XMLElement();
    
    const char* Name() const { return _name.c_str(); }
    const char* GetText() const { return _value.c_str(); }
    
    const char* FindAttribute(const char* name) const {
        for (const auto& attr : _attributes) {
            if (attr.first == name) return attr.second.c_str();
        }
        return nullptr;
    }
    
    int IntValue(int defaultValue = 0) const {
        const char* attr = FindAttribute("value");
        if (!attr) return defaultValue;
        return std::stoi(attr);
    }
    
    bool BoolValue(bool defaultValue = false) const {
        const char* attr = FindAttribute("value");
        if (!attr) return defaultValue;
        return attr[0] == 't' || attr[0] == 'T' || attr[0] == '1';
    }
    
    double DoubleValue(double defaultValue = 0.0) const {
        const char* attr = FindAttribute("value");
        if (!attr) return defaultValue;
        return std::stod(attr);
    }
    
    XMLElement* FirstChildElement(const char* name = nullptr) const;
    XMLElement* NextSiblingElement(const char* name = nullptr) const;
    
    void AddAttribute(const std::string& name, const std::string& value) {
        _attributes.emplace_back(name, value);
    }
    
    void AddChild(XMLNode* child);
    XMLNode* Parent() const { return _parent; }
    void SetParent(XMLNode* parent) { _parent = parent; }
    
    const std::vector<XMLNode*>& Children() const { return _children; }
};

class XMLNode {
protected:
    XMLNode* _parent;
    
public:
    XMLNode() : _parent(nullptr) {}
    virtual ~XMLNode() = default;
    
    virtual XMLElement* ToElement() { return nullptr; }
    virtual const XMLElement* ToElement() const { return nullptr; }
    
    XMLNode* Parent() const { return _parent; }
    void SetParent(XMLNode* parent) { _parent = parent; }
};

inline XMLElement::~XMLElement() {
    for (auto child : _children) delete child;
}

inline void XMLElement::AddChild(XMLNode* child) {
    _children.push_back(child);
    child->SetParent(this);
}

inline XMLElement* XMLElement::FirstChildElement(const char* name) const {
    for (auto child : _children) {
        if (auto elem = child->ToElement()) {
            if (!name || strcmp(elem->Name(), name) == 0) {
                return elem;
            }
        }
    }
    return nullptr;
}

inline XMLElement* XMLElement::NextSiblingElement(const char* name) const {
    if (!_parent) return nullptr;
    auto parent = static_cast<XMLElement*>(_parent);
    bool found = false;
    for (auto child : parent->Children()) {
        if (child == this) {
            found = true;
            continue;
        }
        if (found) {
            if (auto elem = child->ToElement()) {
                if (!name || strcmp(elem->Name(), name) == 0) {
                    return elem;
                }
            }
        }
    }
    return nullptr;
}

class XMLDocument : public XMLNode {
private:
    XMLElement* _root;
    bool _error;
    std::string _errorStr;
    
public:
    XMLDocument() : _root(nullptr), _error(false) {}
    ~XMLDocument() { delete _root; }
    
    XMLElement* RootElement() { return _root; }
    const XMLElement* RootElement() const { return _root; }
    
    bool LoadFile(const char* filename);
    
    bool Error() const { return _error; }
    const char* ErrorStr() const { return _errorStr.c_str(); }
};

inline bool XMLDocument::LoadFile(const char* filename) {
    _error = false;
    _errorStr.clear();
    
    FILE* f = fopen(filename, "r");
    if (!f) {
        _error = true;
        _errorStr = "Cannot open file";
        return false;
    }
    
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    std::unique_ptr<char[]> buffer(new char[size + 1]);
    fread(buffer.get(), 1, size, f);
    buffer[size] = '\0';
    fclose(f);
    
    std::string content(buffer.get());
    
    size_t pos = 0;
    auto skipWhitespace = [&]() {
        while (pos < content.size() && isspace(content[pos])) pos++;
    };
    
    auto readTag = [&]() -> std::string {
        skipWhitespace();
        if (pos >= content.size() || content[pos] != '<') return "";
        pos++;
        
        size_t start = pos;
        while (pos < content.size() && content[pos] != '>') pos++;
        if (pos >= content.size()) return "";
        
        std::string tag = content.substr(start, pos - start);
        pos++;
        return tag;
    };
    
    auto parseAttributes = [&](const std::string& tag, XMLElement* elem) {
        size_t i = 0;
        while (i < tag.size()) {
            while (i < tag.size() && (isspace(tag[i]) || tag[i] == '/')) i++;
            if (i >= tag.size()) break;
            
            size_t attrStart = i;
            while (i < tag.size() && tag[i] != '=' && !isspace(tag[i])) i++;
            if (i >= tag.size() || tag[i] != '=') break;
            
            std::string attrName = tag.substr(attrStart, i - attrStart);
            i++;
            
            while (i < tag.size() && isspace(tag[i])) i++;
            if (i >= tag.size() || (tag[i] != '"' && tag[i] != '\'')) break;
            
            char quote = tag[i];
            i++;
            size_t valueStart = i;
            while (i < tag.size() && tag[i] != quote) i++;
            if (i >= tag.size()) break;
            
            std::string attrValue = tag.substr(valueStart, i - valueStart);
            i++;
            
            elem->AddAttribute(attrName, attrValue);
        }
    };
    
    std::vector<XMLElement*> stack;
    
    while (pos < content.size()) {
        skipWhitespace();
        if (pos >= content.size()) break;
        
        if (content[pos] == '<') {
            std::string tag = readTag();
            if (tag.empty()) continue;
            
            if (tag[0] == '/') {
                std::string closeName = tag.substr(1);
                size_t end = closeName.find_first_of(" \t\n/>");
                closeName = closeName.substr(0, end);
                
                if (!stack.empty()) {
                    stack.pop_back();
                }
            } else if (tag[0] == '!' || tag[0] == '?') {
                continue;
            } else {
                size_t end = tag.find_first_of(" \t\n/>");
                std::string name = tag.substr(0, end);
                
                bool selfClosing = tag.back() == '/';
                
                auto elem = new XMLElement(name);
                parseAttributes(tag.substr(end), elem);
                
                if (stack.empty()) {
                    _root = elem;
                } else {
                    stack.back()->AddChild(elem);
                }
                
                if (!selfClosing) {
                    stack.push_back(elem);
                }
            }
        } else {
            size_t start = pos;
            while (pos < content.size() && content[pos] != '<') pos++;
            std::string text = content.substr(start, pos - start);
            
            if (!stack.empty()) {
                for (char& c : text) {
                    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
                }
                size_t first = text.find_first_not_of(' ');
                size_t last = text.find_last_not_of(' ');
                if (first != std::string::npos) {
                    text = text.substr(first, last - first + 1);
                } else {
                    text.clear();
                }
            }
        }
    }
    
    return _root != nullptr;
}

} // namespace tinyxml2

#endif // TINYXML2_H
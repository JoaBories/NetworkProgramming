#pragma once
#include <algorithm>
#include <raylib.h>
#include <string>
#include <vector>

namespace Utils
{
    inline std::vector<std::string> breakString(const std::string& str, const char delimiter)
    {
        std::vector<std::string> strings;
        std::string temp = str;
        size_t pos = temp.find(delimiter);
        
        while (pos != std::string::npos)
        {
            strings.emplace_back(temp.substr(0, pos));
            temp = temp.substr(pos + 1);
            pos = temp.find(delimiter);
        }
        strings.push_back(temp);
        
        return strings;
    }    
};
    
inline Vector2 operator+ (const Vector2& a, const Vector2& b) { return Vector2(a.x + b.x, a.y + b.y); }
inline Vector2 operator- (const Vector2& a, const Vector2& b) { return Vector2(a.x - b.x, a.y - b.y); }
inline Vector2 operator* (const Vector2& a, const float b) { return Vector2(a.x * b, a.y * b); }
inline Vector2 operator/ (const Vector2& a, const float b) { return Vector2(a.x / b, a.y / b); }

inline Vector2 clamp(const Vector2& a, const Vector2& min, const Vector2& max) { return Vector2(std::clamp(a.x, min.x, max.x), std::clamp(a.y, min.y, max.y)); }

inline bool operator==(const Color& a, const Color& b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }

#pragma once
#include <raylib.h>
#include <string>
#include <vector>

class CatAsset
{
private:
    Texture idle;
    std::vector<Texture> tapTextures;
    
public:
    CatAsset(const std::string& name, int tapNumber);
    ~CatAsset();

    [[nodiscard]] Texture getIdle() const { return idle; }
    [[nodiscard]] Texture getTap(const int tapIndex) const { return tapTextures[tapIndex%tapTextures.size()]; }
};

class Cat
{
private:
    CatAsset* mAsset;
    Vector2 mPosition;
    float mTapping;
    int mTapIndex;
    
public:
    Cat(CatAsset* asset, Vector2 position);
    
    void draw() const;
    void update();
    void tap();
};

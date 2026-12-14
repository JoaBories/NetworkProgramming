#include "Cat.h"

namespace
{
    const std::string catFolder = "resources/cats/";
}

CatAsset::CatAsset(const std::string& name, int tapNumber)
{
    Image temp = LoadImage((catFolder + name + "_idle.png").c_str());
    idle = LoadTextureFromImage(temp);
    UnloadImage(temp);
    
    tapTextures.reserve(tapNumber);
    for (int i = 0; i < tapNumber; i++)
    {
        temp = LoadImage((catFolder + name + "_tap" + std::to_string(i+1) + ".png").c_str());
        tapTextures.push_back(LoadTextureFromImage(temp));
        UnloadImage(temp);
    }
}

CatAsset::~CatAsset()
{
    UnloadTexture(idle);
    for (const Texture& tap : tapTextures)
    {
        UnloadTexture(tap);
    }
    tapTextures.clear();
}

Cat::Cat(CatAsset* asset, const Vector2 position) :
    mAsset(asset), mPosition(position), mTapping(0), mTapIndex(0)
{
}

void Cat::draw() const
{
}

void Cat::update()
{
    if (mTapping > 0.0f) mTapping -= GetFrameTime();
}

void Cat::tap()
{
    mTapIndex++;
    mTapping = 0.25f;
}

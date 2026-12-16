#include "Cat.h"

namespace
{
    const std::string catFolder = "resources/cats/";
}

CatAsset::CatAsset(const std::string& name, int tapNumber)
{
    Image temp = LoadImage((catFolder + name + "_idle.png").c_str());
    mIdle = LoadTextureFromImage(temp);
    UnloadImage(temp);
    
    mTaps.reserve(tapNumber);
    for (int i = 0; i < tapNumber; i++)
    {
        temp = LoadImage((catFolder + name + "_tap" + std::to_string(i+1) + ".png").c_str());
        mTaps.push_back(LoadTextureFromImage(temp));
        UnloadImage(temp);
    }
}

CatAsset::~CatAsset()
{
    UnloadTexture(mIdle);
    for (const Texture& tap : mTaps)
    {
        UnloadTexture(tap);
    }
    mTaps.clear();
}

Cat::Cat(CatAsset* asset, const Vector2 position) :
    mAsset(asset), mPosition(position), mTapping(0), mTapIndex(0)
{
}

void Cat::draw() const
{
    const Rectangle rect = { mPosition.x, mPosition.y, catSize, catSize };
    const Texture texture = mTapping > 0.0f ? mAsset->getTap(mTapIndex) : mAsset->getIdle();
    DrawTexturePro(texture, { 0, 0, (float)texture.width, (float)texture.height }, rect, { rect.width * 0.5f, rect.height * 0.5f }, 0, WHITE);
}

void Cat::update()
{
    if (mTapping > 0.0f) mTapping -= GetFrameTime();
    
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
    {
        Vector2 mousePos = GetMousePosition();
        float minX = mPosition.x - catSize/2.0f;
        float minY = mPosition.y - catSize/2.0f;
        float maxX = mPosition.x + catSize/2.0f;
        float maxY = mPosition.y + catSize/2.0f;
    
        if (mousePos.x > minX && mousePos.x < maxX && mousePos.y > minY && mousePos.y < maxY)
        {
            mPosition = mousePos;
        }
    }
}

void Cat::tap()
{
    mTapIndex++;
    mTapping = 0.1f;
}

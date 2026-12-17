#pragma once
#include <raylib.h>
#include <string>
#include <vector>

constexpr int catSize = 150;

class CatAsset
{
private:
    Texture mIdle;
    std::vector<Texture> mTaps;
    
public:
    CatAsset(const std::string& name, int tapNumber);
    ~CatAsset();

    [[nodiscard]] Texture getIdle() const { return mIdle; }
    [[nodiscard]] Texture getTap(const int tapIndex) const { return mTaps[tapIndex%mTaps.size()]; }
};

class Cat
{
private:
    CatAsset* mAsset;
    Vector2 mPosition;
    float mTapping;
    int mTapIndex;
    
public:
    Cat() = default;
    Cat(CatAsset* asset, Vector2 position);
    
    void draw(const Font& font, const std::string& pseudo) const;
    void update();
    void tap();
    
    void setAsset(CatAsset* asset) { mAsset = asset; }
    
    void setPosition(Vector2 newPosition) { mPosition = newPosition; }
    Vector2 getPosition() const { return mPosition; }
};

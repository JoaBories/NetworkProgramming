#pragma once

#include <raylib.h>
#include <SDL_net.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "Cat.h"
#include "SDL.h"

struct line
{
    std::string lText;
    Color lColor;
    
    line(std::string text, const Color color) : lText(std::move(text)), lColor(color) {}
};

struct theme
{
    Font textFont;
    Font titleFont;
    float textSize;
    float titleSize;
    Color mainColor;
    Color secondaryColor;
    Color textColor;
    Color accentColor;
    
    theme(Color main_, Color secondary_, Color text_, Color accent_, const Font& textFont_, const Font& titleFont_, float textSize_, float titleSize_) :
        mainColor(main_), secondaryColor(secondary_), accentColor(accent_),
        textColor(text_), textFont(textFont_), titleFont(titleFont_),
        textSize(textSize_), titleSize(titleSize_) {}
};

struct serverStatus
{
    std::string ip;
    uint16_t port;
    bool connected;
    
    explicit operator bool() const { return connected; }
};

class Tchat
{
private:
    serverStatus mStatus;
    std::vector<line> mChat;
    std::string mTyping{};
    std::string mLastTyping{};
    
    std::unordered_map<std::string, CatAsset*> mCatAssets;
    std::unordered_map<std::string, Cat> mCats;
    
    std::string mCurrentSkin;
    std::string mPseudo;
    
    uint32_t mTypingPos{0};
    theme mTheme;
    
    bool mShouldQuit{false};
    
    float mBlinkTime{0.0f};
    bool mBlink{false};
    
    float mChatScroll{0.0f};
    
    std::string mGrabbedPseudo;
    
    SDLNet_SocketSet mSet;
    TCPsocket mServerSocket;
    IPaddress mServerAddress;
    
    void resetBlink(bool newBlink);
    void removeLastLine();
    void addLine(std::string text, Color color = BLANK);
    void drawLine(std::string text, float y, Color color) const;
    void tapCat();
    void receiveFromServer();
    Vector2 randomCatPos();
    
public:
    Tchat(const theme& theme, const serverStatus& status);
    ~Tchat();
    void submit(const std::string& input);
    
    void update();
    void draw() const;
    
    bool shouldQuit() const { return mShouldQuit; }
};

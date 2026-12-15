#include "Tchat.h"

#include "Net.h"
#include "raylib.h"
#include <algorithm>
#include <random>

#include "Utils.h"

namespace
{
    bool operator==(const Color& a, const Color& b)
    {
        return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
    }
}

void Tchat::resetBlink(const bool newBlink)
{
    mBlink = newBlink;
    mBlinkTime = 0.5f;
}

void Tchat::removeLastLine()
{
    mChat.erase(mChat.end() - 1);
}

void Tchat::addLine(std::string text, Color color)
{
    mChat.emplace_back(text, color);
}

void Tchat::drawLine(std::string text, float y, Color color) const
{
    DrawTextEx(mTheme.textFont, text.c_str(), { 10.0f, y}, mTheme.textSize, 1.0f, color == BLANK ? mTheme.textColor : color);
}

void Tchat::tapCat()
{
    if (mStatus)
    {
        if (Net::sendMessage("/tap", mServerSocket))
        {
            return;
        }
    }
    
    if (mCats.contains("Offline")) mCats["Offline"].tap();
}

void Tchat::reicvFromServer()
{
    if (SDLNet_CheckSockets(mSet, 1) == 1)
    {
        const std::string msg = Net::receiveFrom(mServerSocket);
        if (!msg.empty())
        {
            if (msg[0] == '/')
            {
                std::vector<std::string> command = Utils::breakString(msg, ' ');
                if (command[0] == "/newcat" && command.size() > 2) // arg1 = pseudo, arg2 = skin name
                {
                    if (mCats.contains(command[1]))
                    {
                        mCats[command[1]].setAsset(mCatAssets[command[2]]);
                    }
                    else
                    {
                        mCats[command[1]] = Cat(mCatAssets[command[2]], randomCatPos());
                    }
                }
                else if (command[0] == "/tap" && command.size() > 1) // arg1 = pseudo
                {
                    if (mCats.contains(command[1])) mCats[command[1]].tap();
                }
                else if (command[0] == "/disconnected" && command.size() > 1) // arg1 = pseudo
                {
                    if (mCats.contains(command[1])) mCats.erase(command[2]);
                    addLine(command[1] + " disconnected", RED);
                }
            }
            else
            {
                addLine(msg);
            }
        }
    }
}

Vector2 Tchat::randomCatPos()
{
    float minX = catSize/2.0f, maxX = (float)GetScreenWidth() - catSize/2.0f;
    float minY = catSize/2.0f, maxY = 0.85f*(float)GetScreenHeight() - catSize/2.0f;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0, 1.0);

    const float x = minX + dist(gen) * maxX-minX;
    const float y = minY + dist(gen) * maxY-minY;
    
    return Vector2(x, y);
}

Tchat::Tchat(const theme& theme, const serverStatus& status) : 
    mStatus(status), mTheme(theme)
{
    mSet = SDLNet_AllocSocketSet(1);
    addLine("! Welcome to KiliChat !", GREEN);
    
    mCatAssets.reserve(3);
    mCatAssets["StylishDuck"] = new CatAsset("StylishDuck", 1);
    mCatAssets["Duck"] = new CatAsset("Duck", 1);
    mCatAssets["FestivDuck"] = new CatAsset("FestivDuck", 1);
    
    mCurrentSkin = "Duck";
    mCats["Offline"] = Cat(mCatAssets[mCurrentSkin], randomCatPos());
}

Tchat::~Tchat()
{
    if (mStatus)
    {
        Net::sendMessage("/disconnect", mServerSocket);
    }
    
    mCatAssets.clear();
}

void Tchat::submit(const std::string& input)
{
    if (input.empty()) return;
    
    if (input[0] == '/')
    {
        std::vector<std::string> command = Utils::breakString(input, ' ');
		
        if (command[0] == "/close")
        {
            mShouldQuit = true;
        }
        else if (command[0] == "/ip" && command.size() > 1)
        {
            mStatus.ip = command[1];
            addLine("Set server ip to: " + mStatus.ip);
        }
        else if (command[0] == "/port" && command.size() > 1)
        {
            mStatus.port = std::stoi(command[1]);
            addLine("Set server port to: " + std::to_string(mStatus.port));
        }
        else if (command[0] == "/skin" && command.size() > 1)
        {
            if (mCatAssets.contains(command[1]))
            {
                mCurrentSkin = command[1];
                if (mStatus)
                {
                    mCats[mPseudo].setAsset(mCatAssets[command[1]]);
                    Net::sendMessage("/skin " + command[1], mServerSocket);
                }
                else
                {
                    mCats["Offline"].setAsset(mCatAssets[command[1]]);
                }
            }
            else
            {
                addLine("Selected skin invalid. Choose among: ", RED);
                for (const auto& [name, asset] : mCatAssets)
                {
                    addLine("- " + name, RED);
                }
            }
        }
        else if (command[0] == "/connect" && command.size() > 1)
        {
            addLine("connecting ...", mTheme.accentColor);
            
            if (mStatus)
            {
                Net::sendMessage("/disconnect", mServerSocket);
                SDLNet_TCP_DelSocket(mSet, mServerSocket);
                Net::closeConnection(mServerSocket);
            }
            
            if (Net::connectToServer(mStatus.ip.c_str(), mStatus.port, mServerSocket, mServerAddress))
            {
                if (Net::sendMessage("/connect " + command[1] + " " + mCurrentSkin, mServerSocket))
                {
                    mCats.erase("Offline");
                    mStatus.connected = true;
                    SDLNet_TCP_AddSocket(mSet, mServerSocket);
                    removeLastLine();
                    addLine("connected to: " + std::string(SDLNet_ResolveIP(&mServerAddress)), GREEN);
                }
                else
                {
                    removeLastLine();
                    addLine("connection failed", RED);
                }
            }
            else
            {
                removeLastLine();
                addLine("connection failed", RED);
            }
        }
        else if (command[0] == "/disconnect" && mStatus)
        {
            if (Net::sendMessage("/disconnect", mServerSocket))
            {
                mStatus.connected = false;
                addLine("diconnected from: " + std::string(SDLNet_ResolveIP(&mServerAddress)), GREEN );
                Net::closeConnection(mServerSocket);
                mCats["Offline"] = Cat(mCatAssets[mCurrentSkin], randomCatPos());
            }
            else
            {
                addLine("disconnection failed", RED);
            }
        }
    }
    else
    {
        if (!mStatus)
        {
            addLine(input);
        }
        else
        {
            addLine("sending ...", mTheme.accentColor);
            if (Net::sendMessage(input, mServerSocket))
            {
                removeLastLine();
            }
            else
            {
                removeLastLine();
                addLine("error sending message", RED);
            }
        }
    }
}

void Tchat::update()
{
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))
    {
        if (IsKeyPressed(KEY_V))
        {
            std::string clip = GetClipboardText();
            mTyping.insert(mTypingPos, clip);
            mTypingPos += (uint32_t)clip.length();
            
            tapCat();
        }
        else if (IsKeyPressed(KEY_C))
        {
            SetClipboardText(mTyping.c_str());
            
            tapCat();
        }
        else if (IsKeyPressed(KEY_X))
        {
            SetClipboardText(mTyping.c_str());
            mTyping.clear();
            mTypingPos = 0;
            
            tapCat();
        }
    }
    
    const char inputChar = static_cast<char>(GetCharPressed());
    if(inputChar != 0)
    {
        mTyping.insert(mTyping.begin() + mTypingPos, inputChar);
        mTypingPos++;
        resetBlink(true);
        
        tapCat();
    }

    const bool backSpacePressed = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    if(backSpacePressed && mTypingPos != 0)
    {
        mTyping.erase(mTyping.begin() + mTypingPos-1);
        mTypingPos--;
        resetBlink(true);
        
        tapCat();
    }
    
    const bool leftPressed = IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT);
    if (leftPressed && mTypingPos > 0)
    {
        mTypingPos--;
        resetBlink(true);
        
        tapCat();
    }
    
    const bool rightPressed = IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT);
    if (rightPressed && mTypingPos < mTyping.length())
    {
        mTypingPos++;
        resetBlink(true);
        
        tapCat();
    }
    
    if (IsKeyPressed(KEY_UP) && !mLastTyping.empty())
    {
        mTyping = mLastTyping;
        mTypingPos = (uint32_t)mTyping.length();
        
        tapCat();
    }
    
    if (IsKeyPressed(KEY_ENTER))
    {
        submit(mTyping);
        
        mLastTyping = mTyping;
        
        mTyping.clear();
        mTypingPos = 0;
        
        tapCat();
    }

    const float scroll = GetMouseWheelMoveV().y;
    if (std::abs(scroll) > 1e-6f)
    {
        const float max = std::max((float)mChat.size() * (mTheme.textSize + 1.0f) - (float)GetScreenHeight() * 0.825f, 0.0f);
        mChatScroll = std::clamp(mChatScroll + scroll * 20.0f, 0.0f, max);
    }
    
    reicvFromServer();
    
    mBlinkTime -= GetFrameTime();
    if (mBlinkTime <= 0) resetBlink(!mBlink);
    
    for (auto& cat : mCats)
    {
        cat.second.update();
    }
}

void Tchat::draw() const
{
    const float h = static_cast<float>(GetScreenHeight());
    const float w = static_cast<float>(GetScreenWidth());
    
    ClearBackground(mTheme.mainColor);
    
    float yAnchor = h*0.85f-mTheme.textSize-10 + mChatScroll;
    for (size_t i = mChat.size()-1;; i--)
    {
        float offset = (float)(mChat.size()-1-i) * (mTheme.textSize + 1.0f);
        drawLine(mChat[i].lText, yAnchor-offset, mChat[i].lColor);
        if (i == 0) break;
    }
    
    DrawRectangleV({ 0, h*0.85f}, {w,    h}, mTheme.secondaryColor);  // bottom box
    DrawRectangleV({ 0, h*0.85f}, {w,    2}, mTheme.accentColor);     // bottom line
    
    DrawRectangleV({10, h*0.85f+10}, {w-20, mTheme.textSize+10}, mTheme.mainColor); // text box
    DrawTextEx(mTheme.textFont, mTyping.c_str(), { 20, h*0.85f+15 }, mTheme.textSize, 1.0f, mTheme.textColor);
    
    const float blinkPos = MeasureTextEx(mTheme.textFont, mTyping.substr(0, mTypingPos).c_str(), mTheme.textSize, 1.0f).x+2;
    if (mBlink) DrawRectangleV({ blinkPos+20, h*0.85f+15 }, { 2, mTheme.textSize }, mTheme.textColor);
    
    DrawTextEx(mTheme.titleFont,"KiliChat", { 20.0f, h*0.925f }, mTheme.titleSize, 1.0f, mTheme.textColor);
    
    const std::string server = mStatus.ip + ":" + std::to_string(mStatus.port);
    const float serverTextSize = MeasureTextEx(mTheme.textFont, server.c_str(), mTheme.textSize, 1.0f).x;
    DrawTextEx(mTheme.textFont, server.c_str(), { w-serverTextSize-20.0f, h*0.925f }, mTheme.textSize, 1.0f, mStatus ? GREEN : RED);
    
    for (const auto& cat : mCats)
    {
        cat.second.draw();
    }
}
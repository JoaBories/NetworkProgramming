#include "Tchat.h"

#include "Net.h"
#include "raylib.h"
#include "Utils.h"
#include <algorithm>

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

Tchat::Tchat(const theme& theme, const serverStatus& status) : 
    mStatus(status), mTheme(theme)
{
    mSet = SDLNet_AllocSocketSet(1);
    addLine("! Welcome to KiliChat !", GREEN);
    
    mCatAssets.reserve(3);
    mCatAssets.emplace_back("StylishDuck", 1);
    mCatAssets.emplace_back("Duck", 1);
    mCatAssets.emplace_back("FestivDuck", 1);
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
        const size_t firstSpace = input.find_first_of(' ');
        std::string command;
        std::string param;
        
        if (firstSpace != std::string::npos)
        {
            command = input.substr(0, firstSpace);
            param = input.substr(firstSpace+1);
        }
        else
        {
            command = input;
            param = "";
        }
		
        if (command == "/close")
        {
            mShouldQuit = true;
        }
        else if (command == "/ip")
        {
            mStatus.ip = param;
            addLine("Set server ip to: " + mStatus.ip);
        }
        else if (command == "/port")
        {
            mStatus.port = std::stoi(param);
            addLine("Set server port to: " + std::to_string(mStatus.port));
        }
        else if (command == "/connect")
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
                if (Net::sendMessage(param, mServerSocket))
                {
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
        else if (command == "/disconnect" && mStatus)
        {
            if (Net::sendMessage("/disconnect", mServerSocket))
            {
                mStatus.connected = false;
                addLine("diconnected from: " + std::string(SDLNet_ResolveIP(&mServerAddress)), GREEN );
                Net::closeConnection(mServerSocket);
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
        }
        else if (IsKeyPressed(KEY_C))
        {
            SetClipboardText(mTyping.c_str());
        }
        else if (IsKeyPressed(KEY_X))
        {
            SetClipboardText(mTyping.c_str());
            mTyping.clear();
            mTypingPos = 0;
        }
    }
    
    const char inputChar = static_cast<char>(GetCharPressed());
    if(inputChar != 0)
    {
        mTyping.insert(mTyping.begin() + mTypingPos, inputChar);
        mTypingPos++;
        resetBlink(true);
    }

    const bool backSpacePressed = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    if(backSpacePressed && mTypingPos != 0)
    {
        mTyping.erase(mTyping.begin() + mTypingPos-1);
        mTypingPos--;
        resetBlink(true);
    }
    
    const bool leftPressed = IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT);
    if (leftPressed && mTypingPos > 0)
    {
        mTypingPos--;
        resetBlink(true);
    }
    
    const bool rightPressed = IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT);
    if (rightPressed && mTypingPos < mTyping.length())
    {
        mTypingPos++;
        resetBlink(true);
    }
    
    if (IsKeyPressed(KEY_UP) && !mLastTyping.empty())
    {
        mTyping = mLastTyping;
        mTypingPos = (uint32_t)mTyping.length();
    }
    
    if (IsKeyPressed(KEY_ENTER))
    {
        submit(mTyping);
        
        mLastTyping = mTyping;
        
        mTyping.clear();
        mTypingPos = 0;
    }

    const float scroll = GetMouseWheelMoveV().y;
    if (std::abs(scroll) > 1e-6f)
    {
        const float max = std::max((float)mChat.size() * (mTheme.textSize + 1.0f) - (float)GetScreenHeight() * 0.825f, 0.0f);
        mChatScroll = std::clamp(mChatScroll + scroll * 20.0f, 0.0f, max);
    }
    
    if (SDLNet_CheckSockets(mSet, 1) == 1)
    {
        const std::string msg = Net::receiveFrom(mServerSocket);
        if (!msg.empty())
        {
            addLine(msg);
        }
    }
    
    mBlinkTime -= GetFrameTime();
    if (mBlinkTime <= 0) resetBlink(!mBlink);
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
}
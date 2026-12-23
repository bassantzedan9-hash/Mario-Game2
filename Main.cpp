#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <sstream>
#include <string>
#include <SFML/Audio.hpp>
#include <iomanip>
#include <time.h>
#include "TiledMapRenderer.h"
using namespace std;
using namespace sf;

void start();
void handleEvents();
void update();
void resetgame();
void animation(float& timer, float deltat, int& counter, Sprite& sprite, int framecount, int framewidth, int frameheight, int y) {
    timer += deltat;
    if (timer >= 0.17)
    {
        timer = 0.0f;
        counter %= framecount;
        sprite.setTextureRect(IntRect(counter * framewidth, y, framewidth, frameheight));

    }
}
void draw();
int windowwidth = 1000;
int windowheight = 800;
Texture texture;
Sprite background;


Texture texture2;
Sprite coin1;
Sprite coin2;
Sprite coin3;

Texture texture3;
Sprite walking;
Texture texture4;
Sprite gomba;

Texture texture5;
Sprite jumping;

Texture texture6;
Sprite mariodeath;

Texture texture7;
Sprite mariovictory;

RectangleShape hitboxcoin1;
RectangleShape hitboxcoin2;
RectangleShape hitboxcoin3;
RectangleShape hitboxwalking;
RectangleShape hitboxgomba1;

Sprite pausemenupage;
Sprite mainmenupage;
Sprite creditspage;

Text mainmenu[3];
int selectedmenubutton = 0;

Text pausemenu[4];
int pauseselected = 0;

SoundBuffer buffer1, buffer2, buffer3, buffer4, buffer5;
Sound mariomusic, mariojump, collectcoins, deathsound, gameoversound;
Font font;
Text scoreText;
Text credits;
Text mainMenu[3];
Text pauseMenu[4];
Text gameovertext;
Text victorytext;

View view(FloatRect(0, 0, windowwidth, windowheight));
const float gravity = 980.0f;


int frame = 3;
int counter = 0;
Clock clock1;
const float groundY = 500.0f;
float deltaTime = 0.0f;
const float jumpspeed = 500.0f;
float timer = 0.0f;
int coincounter = 9;
int gombacounter = 3;
int currentwindow = 0;//0 = main , 1 = game , 2 = credit , 3 = pause , 4 = game over ,5 = victory 
int score = 0;
float velocityY = 0.0f;
bool isJumping = false;
bool onground = false;
bool iswalking = true;
bool isdeath = false;
bool iscoin1collected = false;
bool iscoin2collected = false;
bool iscoin3collected = false;
bool deathsoundplayed = false;
bool gameoversoundplayed = false;
bool isvictory = false;


RenderWindow window(VideoMode(windowwidth, windowheight), " mario game ;)");
Event event;
TiledMapRenderer tiledMap;
const string tiledMapPath = "untitled.tmx";

// Tiled collision layers
vector<FloatRect> greenhitboxs;
vector<FloatRect> gaps;
vector<FloatRect> upperhitboxsincscore;
vector<FloatRect> upperhitboxsnoeffect;
vector<FloatRect> victoryhome;
//vector<RectangleShape> debugOverlays;

int main()
{
    start();

    while (window.isOpen())
    {
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed)
                window.close();
            handleEvents();
        }
        update();
        window.clear();
        draw();
        window.display();
    }

    return 0;
}

void start()
{
    window.setFramerateLimit(60);
    //main menu
    mainmenupage.setTexture(texture);
    mainmenupage.setTextureRect(IntRect(0, 0, 1000, 800));
    String mainmenustrings[3] = { "Play","Credits","Exit" };
    if (!font.loadFromFile("font.TTF")) {
        cout << "error font not found!!" << endl;
    }
    for (int i = 0; i < 3; i++) {
        mainmenu[i].setFont(font);
        mainmenu[i].setFillColor(Color::Black);
        mainmenu[i].setString(mainmenustrings[i]);
        mainmenu[i].setPosition(Vector2f(windowwidth / 2, 300 + i * 100));
        mainmenu[i].setOrigin(mainmenu[i].getGlobalBounds().width / 2, mainmenu[i].getGlobalBounds().height / 2);
        mainmenu[i].setCharacterSize(70);

    }
    mainmenu[selectedmenubutton].setFillColor(Color::Magenta);

    //pause menu
    pausemenupage.setTexture(texture);
    pausemenupage.setTextureRect(IntRect(0, 0, 1000, 800));
    string pausemenustring[4] = { "Resume", "Start a new game", "Credits", "Exit" };
    for (int i = 0; i < 4; i++) {
        pausemenu[i].setFont(font);
        pausemenu[i].setFillColor(Color::Black);
        pausemenu[i].setString(pausemenustring[i]);
        pausemenu[i].setPosition(Vector2f(windowwidth / 2, 240 + i * 95));
        pausemenu[i].setOrigin(pausemenu[i].getGlobalBounds().width / 2, pausemenu[i].getGlobalBounds().height / 2);
        pausemenu[i].setCharacterSize(55);
    }
    //credits
    creditspage.setTexture(texture);
    creditspage.setTextureRect(IntRect(0, 0, 1000, 800));
    credits.setFont(font);
    credits.setString("Press Esc or Enter to return");
    credits.setCharacterSize(42);
    credits.setPosition(500, 400);
    //score
    font.loadFromFile("font.TTF");
    if (!font.loadFromFile("font.TTF")) {
        cout << "error font not found!!" << endl;
    }
    scoreText.setFont(font);
    scoreText.setCharacterSize(40);
    scoreText.setFillColor(Color::Blue);
    scoreText.setOutlineColor(Color::Cyan);
    scoreText.setOutlineThickness(4);
    scoreText.setPosition(20, 20);
    //background

    texture.loadFromFile("background.jpg");
    background.setTexture(texture);
    background.setTextureRect(IntRect(0, 0, 5000, 800));


    //coin

    texture2.loadFromFile("coin animation.png");
    coin1.setTexture(texture2);
    coin1.setPosition(300, 735);
    hitboxcoin1.setSize(Vector2f(20, 24));
    hitboxcoin1.setFillColor(Color(255, 0, 0, 0));

    coin2.setTexture(texture2);
    coin2.setPosition(800, 735);
    hitboxcoin2.setSize(Vector2f(20, 24));
    hitboxcoin2.setFillColor(Color(255, 0, 0, 0));

    coin3.setTexture(texture2);
    coin3.setPosition(2000, 735);
    hitboxcoin3.setSize(Vector2f(20, 24));
    hitboxcoin3.setFillColor(Color(255, 0, 0, 0));



    //mario walking

    texture3.loadFromFile("mario walk animation.png");
    walking.setTexture(texture3);
    walking.setPosition(0, 695);
    walking.setScale(0.8,0.8);
    hitboxwalking.setSize(Vector2f(35, 60));
    hitboxwalking.setFillColor(Color(255, 0, 0, 0));
    //mario jumping

    texture5.loadFromFile("mario jump.png");
    jumping.setTexture(texture5);
    jumping.setOrigin(jumping.getPosition().x, jumping.getPosition().y);
    jumping.setPosition(0, 655);

    //gomba

    texture4.loadFromFile("gomba.png");
    gomba.setTexture(texture4);
    gomba.setPosition(1500, 715);
    gomba.setScale(0.2, 0.2);
    hitboxgomba1.setSize(Vector2f(20, 20));
    hitboxgomba1.setScale(0.2, 0.2);
    hitboxgomba1.setPosition(1500, 725);
    hitboxgomba1.setOrigin(hitboxgomba1.getGlobalBounds().width / 2, hitboxgomba1.getGlobalBounds().height / 2);
    hitboxgomba1.setFillColor(Color(255, 0, 0, 60));


    //mario death

    texture6.loadFromFile("mario_death(i think).png");
    mariodeath.setTexture(texture6);
    mariodeath.setOrigin(mariodeath.getPosition().x, mariodeath.getPosition().y);
    mariodeath.setPosition(0, 675);
    mariodeath.setScale(0.5, 0.5);
    //game over
    gameovertext.setFont(font);
    gameovertext.setCharacterSize(60);
    gameovertext.setFillColor(Color::Blue);
    gameovertext.setOutlineColor(Color::Cyan);
    gameovertext.setOutlineThickness(8);
    gameovertext.setPosition(windowwidth / 2, windowheight / 2);
    gameovertext.setOrigin(gameovertext.getPosition().x / 2, gameovertext.getPosition().y / 2);
    gameovertext.setString("GAME OVER");
    //victory
    victorytext.setFont(font);
    victorytext.setCharacterSize(60);
    victorytext.setFillColor(Color::Blue);
    victorytext.setOutlineColor(Color::Cyan);
    victorytext.setOutlineThickness(8);
    victorytext.setPosition(windowwidth / 2, windowheight / 2);
    victorytext.setOrigin(victorytext.getPosition().x / 2,  victorytext.getPosition().y / 2);
    victorytext.setString("YOU WIN");

    //mariovictory
    texture7.loadFromFile("mario_victory(i think).png");
    mariovictory.setTexture(texture7);

    //sounds

    if (buffer1.loadFromFile("mariomusic.mp3")) {
        mariomusic.setBuffer(buffer1);
        mariomusic.setLoop(true);
        mariomusic.setVolume(40.f);
        mariomusic.play();
    }
    else {
        cout << "error buffer1 not found!!" << endl;
    }

    if (buffer2.loadFromFile("mariojump.mp3")) {
        mariojump.setBuffer(buffer2);
    }
    else {
        cout << "error buffer2 not found!!" << endl;
    }

    if (buffer3.loadFromFile("mario_coin_sound.mp3")) {
        collectcoins.setBuffer(buffer3);
    }
    else {
        cout << "error buffer3 not found!!" << endl;
    }

    if (buffer4.loadFromFile("Mario Death - QuickSounds.com.mp3")) {
        deathsound.setBuffer(buffer4);
    }
    else {
        cout << "error buffer4 not found!!" << endl;
    }

    if (buffer5.loadFromFile("mariogameover.mp3")) {
        gameoversound.setBuffer(buffer5);
    }
    else {
        cout << "error buffer5 not found!!" << endl;
    }


    //tiled
   //debugOverlays.clear();
   if(!tiledMap.load(tiledMapPath))
   {
       cerr << tiledMap.getLastError() << endl;
       return;
   }

    tiledMap.forEachObjectInLayer("green hitboxs", [&](const tmx::Object& object)
        {
            tmx::FloatRect aabb = object.getAABB();
            if (aabb.width <= 0.f || aabb.height <= 0.f)
                return;

             //store boxes for collision (SFML FloatRect)
            greenhitboxs.push_back(FloatRect(aabb.left, aabb.top, aabb.width, aabb.height));

             //storing red boxes for debug overlay (SFML RectangleShape)
             //RectangleShape rect(Vector2f(aabb.width, aabb.height));
             //rect.setPosition(aabb.left, aabb.top);
             //rect.setFillColor(Color(255, 0, 0, 96));
             //rect.setOutlineColor(Color::Red);
             //rect.setOutlineThickness(1.f);
             //debugOverlays.push_back(rect);
        });
   

    tiledMap.forEachObjectInLayer("gaps", [&](const tmx::Object& object)
        {
            tmx::FloatRect aabb = object.getAABB();
            if (aabb.width <= 0.f || aabb.height <= 0.f)
                return;

            //store boxes for collision (SFML FloatRect)
            gaps.push_back(FloatRect(aabb.left, aabb.top, aabb.width, aabb.height));

            //storing red boxes for debug overlay (SFML RectangleShape)
            //RectangleShape rect(Vector2f(aabb.width, aabb.height));
            //rect.setPosition(aabb.left, aabb.top);
            //rect.setFillColor(Color(255, 0, 0, 96));
            //rect.setOutlineColor(Color::Red);
            //rect.setOutlineThickness(1.f);
            //debugOverlays.push_back(rect);
        });
   
    tiledMap.forEachObjectInLayer("upper hitboxes inc score", [&](const tmx::Object& object)
        {
            tmx::FloatRect aabb = object.getAABB();
            if (aabb.width <= 0.f || aabb.height <= 0.f)
                return;

            //store boxes for collision (SFML FloatRect)
            upperhitboxsincscore.push_back(FloatRect(aabb.left, aabb.top, aabb.width, aabb.height));

            //storing red boxes for debug overlay (SFML RectangleShape)
            //RectangleShape rect(Vector2f(aabb.width, aabb.height));
            //rect.setPosition(aabb.left, aabb.top);
            //rect.setFillColor(Color(255, 0, 0, 96));
            //rect.setOutlineColor(Color::Red);
            //rect.setOutlineThickness(1.f);
            //debugOverlays.push_back(rect);
        }); 
    tiledMap.forEachObjectInLayer("upper hitboxes non coinage", [&](const tmx::Object& object)
            {
                tmx::FloatRect aabb = object.getAABB();
                if (aabb.width <= 0.f || aabb.height <= 0.f)
                    return;

                //store boxes for collision (SFML FloatRect)
                upperhitboxsnoeffect.push_back(FloatRect(aabb.left, aabb.top, aabb.width, aabb.height));

                //storing red boxes for debug overlay (SFML RectangleShape)
                //RectangleShape rect(Vector2f(aabb.width, aabb.height));
                //rect.setPosition(aabb.left, aabb.top);
                //rect.setFillColor(Color(255, 0, 0, 96));
                //rect.setOutlineColor(Color::Red);
                //rect.setOutlineThickness(1.f);
                //debugOverlays.push_back(rect);
            });
    tiledMap.forEachObjectInLayer("victory home", [&](const tmx::Object& object)
        {
            tmx::FloatRect aabb = object.getAABB();
            if (aabb.width <= 0.f || aabb.height <= 0.f)
                return;

            //store boxes for collision (SFML FloatRect)
             victoryhome.push_back(FloatRect(aabb.left, aabb.top, aabb.width, aabb.height));

            //storing red boxes for debug overlay (SFML RectangleShape)
            //RectangleShape rect(Vector2f(aabb.width, aabb.height));
            //rect.setPosition(aabb.left, aabb.top);
            //rect.setFillColor(Color(255, 0, 0, 96));
            //rect.setOutlineColor(Color::Red);
            //rect.setOutlineThickness(1.f);
            //debugOverlays.push_back(rect);
        });

}

void update()
{
    if (isJumping)
        view.setCenter(jumping.getPosition().x + 500, 400);
    else
        view.setCenter(walking.getPosition().x + 500, 400);

    deltaTime = clock1.restart().asSeconds();
   

    if (Keyboard::isKeyPressed(Keyboard::Right)) {
        counter = (counter + 1) % frame;
        if (isJumping)
            jumping.move(5, 0);
        else
            walking.move(5, 0);
    }

    if (Keyboard::isKeyPressed(Keyboard::Left)) {
        counter = (counter + 1) % frame;
        if (isJumping)
            jumping.move(-5, 0);
        else
            walking.move(-5, 0);
    }

    if (isJumping)
        hitboxwalking.setPosition(jumping.getPosition().x + 10, jumping.getPosition().y + 10);
    else
        hitboxwalking.setPosition(walking.getPosition().x + walking.getGlobalBounds().width / 2 - 30,
            walking.getPosition().y + walking.getGlobalBounds().height / 2 - 20);
    //green hitboxes
    onground = false;
    for (int i = 0; i < greenhitboxs.size(); i++)
    {
        if (hitboxwalking.getGlobalBounds().intersects(greenhitboxs[i]))
        {
           

            if (velocityY >= 0 && hitboxwalking.getGlobalBounds().top + hitboxwalking.getGlobalBounds().height - 15 <= greenhitboxs[i].top + 15)
            {
                float newY = greenhitboxs[i].top - hitboxwalking.getGlobalBounds().height - 10;
                walking.setPosition(walking.getPosition().x, newY);
                jumping.setPosition(jumping.getPosition().x, newY);
                velocityY = 0;
                isJumping = false;
                onground = true;
            }
            else
            {
                if (isJumping)
                    jumping.move(-5, 0);
                else         
                    walking.move(-5, 0);
            }
        }
    }
    velocityY += gravity * deltaTime;
    if (isJumping) {
        jumping.move(0, velocityY * deltaTime);
        if (jumping.getPosition().y >= 695) {
            walking.setPosition(jumping.getPosition().x, 695);
            jumping.setPosition(jumping.getPosition().x, 695);
            velocityY = 0;
            isJumping = false;
            onground = true;
        }
    }
    else if (!onground && walking.getPosition().y < 695) {
        walking.move(0, velocityY * deltaTime);
        if (walking.getPosition().y >= 695) {
            walking.setPosition(walking.getPosition().x, 695);
            velocityY = 0;
            onground = true;
        }
    }
    else if (walking.getPosition().y >= 695) {
        onground = true;
    }

    walking.setTextureRect(IntRect(counter * 128, 0, 128, 108));

    // coin
    animation(timer, deltaTime, coincounter, coin1, 9, 32, 24, 685);
    animation(timer, deltaTime, coincounter, coin2, 9, 32, 24, 685);
    animation(timer, deltaTime, coincounter, coin3, 9, 32, 24, 685);
    coin1.setTextureRect(IntRect(coincounter * 32, 0, 30, 24));
    coin2.setTextureRect(IntRect(coincounter * 32, 0, 30, 24));
    coin3.setTextureRect(IntRect(coincounter * 32, 0, 30, 24));
    hitboxcoin1.setPosition(coin1.getPosition().x + coin1.getGlobalBounds().width / 2 - 10, coin1.getPosition().y + coin1.getGlobalBounds().height / 2 - 6);
    hitboxcoin2.setPosition(coin2.getPosition().x + coin2.getGlobalBounds().width / 2 - 10, coin2.getPosition().y + coin2.getGlobalBounds().height / 2 - 6);
    hitboxcoin3.setPosition(coin3.getPosition().x + coin3.getGlobalBounds().width / 2 - 10, coin3.getPosition().y + coin3.getGlobalBounds().height / 2 - 6);
    scoreText.setString("score : " + to_string(score));

    if (!iscoin1collected && hitboxwalking.getGlobalBounds().intersects(hitboxcoin1.getGlobalBounds())) {
        coin1.setPosition(windowwidth, -100);
        collectcoins.play();
        score++;
        iscoin1collected = true;
    }
    if (!iscoin2collected && hitboxwalking.getGlobalBounds().intersects(hitboxcoin2.getGlobalBounds())) {
        coin2.setPosition(windowwidth, -100);
        collectcoins.play();
        score++;
        iscoin2collected = true;
    }
    if (!iscoin3collected && hitboxwalking.getGlobalBounds().intersects(hitboxcoin3.getGlobalBounds())) {
        coin3.setPosition(windowwidth, -100);
        collectcoins.play();
        score++;
        iscoin3collected = true;
    }

    // gomba
    animation(timer, deltaTime, gombacounter, gomba, 3, 22, 10, 685);
    gomba.setTextureRect(IntRect(gombacounter * 222, 0, 222, 210));
    hitboxgomba1.setPosition(gomba.getPosition().x + gomba.getGlobalBounds().width / 2,
        gomba.getPosition().y + gomba.getGlobalBounds().height / 2);

    if (!isdeath && gomba.getPosition().y > -500 &&
        hitboxwalking.getGlobalBounds().intersects(hitboxgomba1.getGlobalBounds()))
    {

        if (isJumping && velocityY > 0.f && (hitboxwalking.getGlobalBounds().top + hitboxwalking.getGlobalBounds().height) <= (hitboxgomba1.getGlobalBounds().top + hitboxgomba1.getGlobalBounds().height * 0.65f))
        {
            gomba.setPosition(windowwidth + 500, -1000);
            hitboxgomba1.setPosition(windowwidth + 500, -1000);
            score++;
            collectcoins.play();
            velocityY = -jumpspeed * 0.6f;
            isJumping = true;
            onground = false;
            jumping.setPosition(walking.getPosition().x, walking.getPosition().y);
        }
        else
        {
            if (isJumping) mariodeath.setPosition(jumping.getPosition().x, jumping.getPosition().y);
            else           mariodeath.setPosition(walking.getPosition().x, walking.getPosition().y);

            isdeath = true;
            isJumping = false;
            onground = false;

            if (!deathsoundplayed) {
                deathsound.play();
                deathsoundplayed = true;
            }
            currentwindow = 4;
            if (!gameoversoundplayed) {
                gameoversound.play();
                gameoversoundplayed = true;
            }
        }
    }

    // upper hitboxes inc score
    for (int i = 0; i < upperhitboxsincscore.size(); i++) {
        if (hitboxwalking.getGlobalBounds().intersects(upperhitboxsincscore[i]) && velocityY < 0) {
            score++;
            collectcoins.play();
            velocityY = 80.0f;
        }
    }

    // upper hitboxes no effect
    for (int i = 0; i < upperhitboxsnoeffect.size(); i++) {
        if (hitboxwalking.getGlobalBounds().intersects(upperhitboxsnoeffect[i]) && velocityY < 0) {
            velocityY = 80.0f;
        }
    }

    // victory home
    for (int i = 0; i < victoryhome.size(); i++) {
        if (hitboxwalking.getGlobalBounds().intersects(victoryhome[i])) {
            isvictory = true;
            mariovictory.setPosition(windowwidth / 2 - 100, windowheight / 2 - 100);
            currentwindow = 5;
            break;
        }
    }
}

void handleEvents()
{
    if (event.type != Event::KeyPressed)
        return;

    if (currentwindow == 0) { // main menu
        if (event.key.code == Keyboard::Down) {
            selectedmenubutton++;
            if (selectedmenubutton >= 3)
                selectedmenubutton = 0;
        }
        if (event.key.code == Keyboard::Up) {
            selectedmenubutton--;
            if (selectedmenubutton < 0)
                selectedmenubutton = 2;
        }
        if (event.key.code == Keyboard::Enter) {
            if (selectedmenubutton == 0)
                currentwindow = 1;
            if (selectedmenubutton == 1)
                currentwindow = 2;
            if (selectedmenubutton == 2)
                window.close();
        }
    }

    else if (currentwindow == 1) { // game
        if (event.key.code == Keyboard::Space && !isdeath && (onground || !isJumping)) {
            mariojump.play();
            velocityY = -jumpspeed;
            isJumping = true;
            onground = false;
            jumping.setPosition(walking.getPosition().x, walking.getPosition().y);
        }
        if (event.key.code == Keyboard::P) {
            pauseselected = 0;
            currentwindow = 3;
        }
    }
    else if (currentwindow == 2) { // credits
        if (event.key.code == Keyboard::Escape || event.key.code == Keyboard::Enter) {
            currentwindow = 0;
        }
    }
    else if (currentwindow == 3) { // pause menu
        if (event.key.code == Keyboard::Up) {
            pauseselected--;
            if (pauseselected < 0)
                pauseselected = 3;
        }
        if (event.key.code == Keyboard::Down) {
            pauseselected++;
            if (pauseselected >= 4)
                pauseselected = 0;
        }
        if (event.key.code == Keyboard::Enter) {
            if (pauseselected == 0)
                currentwindow = 1;
            if (pauseselected == 1) {
                resetgame();
                currentwindow = 1;
            }
            if (pauseselected == 2)
                currentwindow = 2;
            if (pauseselected == 3)
                window.close();
        }
    }
    else if (currentwindow == 4) {
        if (event.key.code == Keyboard::Enter) {
            resetgame();
            currentwindow = 1;
        }
        if (event.key.code == Keyboard::Escape) {
            resetgame();
            currentwindow = 0;
        }
    }
    else if (currentwindow==5)
    {
        if (event.key.code == Keyboard::Enter) {
            resetgame();
            currentwindow = 1;
        }
        if (event.key.code == Keyboard::Escape) {
            resetgame();
            currentwindow = 0;
        }
    }
}
void draw()
{
    
    if (currentwindow == 0)
    {
        window.draw(mainmenupage);
        for (int i = 0; i < 3; i++)
        {
            if (i == selectedmenubutton) {
                mainmenu[i].setFillColor(Color::Magenta);
            }
            else
            {
                mainmenu[i].setFillColor(Color::Black);
            }
            window.draw(mainmenu[i]);
        }
    }
    else if (currentwindow == 2) {
        window.draw(creditspage);
        window.draw(credits);

    }
    else if (currentwindow == 3)
    {
        window.draw(pausemenupage);
        for (int i = 0; i < 4; i++)
        {
            if (i == pauseselected) {
                pausemenu[i].setFillColor(Color::Magenta);
            }
            else
            {
                pausemenu[i].setFillColor(Color::Black);
            }
            window.draw(pausemenu[i]);
        }

    }
    else if (currentwindow == 1) {
        window.setView(view);
        window.draw(background);
        //tiled

        if (tiledMap.isLoaded())
        {
            window.draw(tiledMap);
            // --- 3. Draw debug overlays ---
            // for (const RectangleShape& overlay : debugOverlays)
            //{
            //    window.draw(overlay);
            //}
        }
        window.draw(coin1);
        window.draw(coin2);
        window.draw(coin3);

        if (isJumping)
        {
            window.draw(jumping);

        }
        else if (isdeath) {
            window.draw(mariodeath);
        }
        else
        {
            window.draw(walking);
        }


        window.draw(gomba);
        window.draw(hitboxwalking);
      
        window.draw(hitboxcoin1);
        window.draw(hitboxcoin2);
        window.draw(hitboxcoin3);
        window.draw(hitboxgomba1);
       
        window.setView(window.getDefaultView());
        window.draw(scoreText);

    }
    else if (currentwindow == 4) {
        window.draw(gameovertext);
        window.draw(scoreText);
    }
    else if (currentwindow == 5) {
        window.draw(mariovictory);
        window.draw(victorytext);
        window.draw(scoreText);
    }
  

}
    void resetgame() {
        score = 0;
        velocityY = 0.0f;
        timer = 0.0f;
        counter = 0;
        isJumping = false;
        onground = false;
        isdeath = false;
        iscoin1collected = false;
        iscoin2collected = false;
        iscoin3collected = false;
        deathsoundplayed = false;
        gameoversoundplayed = false;
        isvictory = false;

        coin1.setPosition(300, 735);
        coin2.setPosition(800, 735);
        coin3.setPosition(2000, 735);

        walking.setPosition(0, 695);
        jumping.setPosition(0, 695);
        mariodeath.setPosition(0, 675);
        gomba.setPosition(1500, 700);
        hitboxgomba1.setPosition(1500, 710);

        view.setCenter(windowwidth / 2, windowheight / 2);
        scoreText.setString("score : 0");
    }
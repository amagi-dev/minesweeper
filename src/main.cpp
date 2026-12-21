#include <iostream>
#include <cstdlib>
#include <random>

#include <raylib.h>
#include <glm/glm.hpp>
#include <box2d/box2d.h>


namespace
{
    struct Cell;

    // random
    // std::random_device rd;
    const unsigned int kSeed = 12345u; // seed
    std::mt19937 gen(kSeed);
    // std::mt19937 gen(rd());

    std::uniform_int_distribution<int> dice(0,100);

    // get random int in range is min <= max
    int GetRandomInt()
    {
        return dice(gen);
    }

    // 384 × 288	48 × 36

    const int CELL_SIZE = 8;                            // cell size

    const Vector2 window = {(float)1440,(float)1440};   // 4K window size
    //const Vector2 window = {(float)720,(float)720};   // window size

    const Vector2 screen = {(float)256,(float)256};     // render texture size

    std::vector<Cell> map;                      // stage data
    std::vector<glm::ivec2> stack;              // stack data
    glm::ivec2 currentCell = glm::ivec2(0,0);   // current cell
    bool isControlDisable = false;              // disable during animation

    enum class State
    {
        Opened,     //
        stack,      // int stack
        Close,      //
    };

    // animation
    enum class AnimationState
    {
        UnPlayed,
        Playing,
        Played,
    };
    class Timer
    {
    private:
        float target = 0;
        float current = 0;

        bool isTimeUp = false;

    public:

        Timer()
        {
            target = 0.04f;
        }


        void Update()
        {
            if(isTimeUp == false)
            {
                current += GetFrameTime();

                std::cout<<current<<std::endl;

                if(current > target)
                {
                    current = 0.0f;
                    isTimeUp = true;
                }
            }
        }

        // if timeup ?
        bool getIsTimeUp()
        {
            return isTimeUp;
        }
    };

    struct Cell
    {
        glm::ivec2 position = glm::ivec2(0,0);  // position
        State state = State::Close;             // cell state
        bool isBomb = false;                    // is a bomb cell
        int numberBombs = 0;                    // number of bombs

        // physics
        b2BodyDef def;
        b2BodyId body;
        b2ShapeId shape;

        Timer timer;
        AnimationState aniState = AnimationState::UnPlayed;    // animation state
    };

    // get mouse position in render texture
    glm::vec2 GetMousePositionFromScreen()
    {
        float screenRadio  = 256.0f / 1440.0f; // get radio window to screen

        // cancel out floatting point error
        glm::vec2 mouse = glm::vec2((float)GetMouseX() * screenRadio,(float)GetMouseY() * screenRadio);
        mouse.x = (int)(mouse.x);
        mouse.y = (int)(mouse.y);

        return mouse;
    }

    // Open Cell
    Cell* GetCell(const glm::ivec2 cell)
    {
        int index = (cell.y * (int)(screen.x / CELL_SIZE)) + cell.x;    // calc index from position

        if( (index < 0) || (index >= (int)map.size()) )
        {
            return NULL;
        }

        return &map.at(index);
    }

    // Convert position into cells
    glm::ivec2 GetCellFromPosition(const glm::ivec2 position)
    {
        glm::ivec2 cell;
        cell.x = position.x / CELL_SIZE;
        cell.y = position.y / CELL_SIZE;

        return cell;
    }


    // check area
    const std::vector<Vector2> checkArea = {
        {-1,-1},
        {0,-1},
        {1,-1},

        {-1,0},
        {1,0},

        {-1,1},
        {0,1},
        {1,1}
    };



    // check if bomb or opened cell is around the cell
    // true is no bombs in aronud cell
    bool CheckEmptyAround(const glm::ivec2 cell)
    {
        int bombs = 0;  // bombs count
        Cell *current = NULL;

        for(int i = 0; i < (int)checkArea.size(); i++)
        {
            current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));

            // map is out of range
            if(current == NULL)
            {
                return false;
            }

            if(current->isBomb == true)
            {
                bombs++;
            }
        }

        if(bombs != 0)
        {
            std::cout<<bombs<<std::endl;
            GetCell(cell)->numberBombs = bombs;

            return false;
        }

        GetCell(cell)->numberBombs = 0;

        return true;
    }

    // add cell to stack
    void AddStack(const glm::ivec2 cell)
    {
        for(int i = 0; i < (int)checkArea.size(); i++)
        {
            Cell *current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));  // get cell data

            // map is out of range
            if(current == NULL)
            {
                continue;
            }

            if(current->state == State::stack)
            {
                stack.push_back(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));
                current->state = State::Opened;
                current->aniState = AnimationState::Playing;
            }
        }
    }

    void SetMap(const glm::ivec2 cell)
    {
        for(int i = 0; i < (int)checkArea.size(); i++)
        {
            Cell *current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));  // get cell data

            // map is out of range
            if(current == NULL)
            {
                continue;
            }

            if(current->state != State::Opened)
            {
                current->state = State::stack;
            }
        }
    }

    // map array count is 1024
    void Open(const glm::ivec2 cell)
    {

        GetCell(cell)->state = State::Opened;
        if(CheckEmptyAround(cell) == true)
        {
            SetMap(cell);   // around cell is opened
            AddStack(cell); // add to stack
        }

        GetCell(cell)->aniState = AnimationState::Played;

        for(int i = 0 ; i < (int)stack.size(); i++)
        {
            if(CheckEmptyAround(stack[i]) == true)
            {
                SetMap(stack[i]);   // around cell is opened
                AddStack(stack[i]); // add to stack
            }
        }

        // stack.clear(); // clear stack
    }


    void Animation()
    {
        if(stack.size() > 0)
        {

            Cell *current = GetCell(*stack.begin());

            if(current->aniState == AnimationState::Playing)
            {
                current->timer.Update();

                if(current->timer.getIsTimeUp() == true)
                {
                    current->state = State::Opened;
                    current->aniState = AnimationState::Played;
                    stack.erase(stack.begin());

                }
            }
        }
    }
}

int main()
{
    InitWindow(window.x,window.y,"Test");   // init window

    // render texture
    RenderTexture2D target = LoadRenderTexture((int)screen.x,(int)screen.y);
    SetTextureFilter(target.texture,TEXTURE_FILTER_POINT);

    Font font = LoadFont("assets/font.ttf");            // load font
    Image image = LoadImage("assets/sheet.png");        // load font image
    Texture2D texture = LoadTextureFromImage(image);    // load font texture
    SetTextureFilter(texture,TEXTURE_FILTER_POINT);     // filtering

    // camera
    Camera2D camera = { };                  // init camera
    camera.target = (Vector2){0.0f,0.0f};   // center
    camera.offset = (Vector2({0.0f,0.0f})); // offset
    camera.rotation = 0.0f;                 // rotation
    camera.zoom = 1.0f;                     // zoom

    // Collision
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = b2Vec2{0.0f,0.0f};
    b2WorldId worldId = b2CreateWorld(&worldDef);

    // INFO: Initialize
    map.resize( (int)( (screen.x * screen.y) / (CELL_SIZE * CELL_SIZE)) );
    for(int y = 0; y < (screen.y / (CELL_SIZE)); y++)
    {
        for(int x = 0; x < (screen.x / (CELL_SIZE)); x++)
        {
            int index = (y * (int)(screen.x / CELL_SIZE)) + x;
            map[index].position = glm::ivec2(x * CELL_SIZE,(y * CELL_SIZE));

            int random = GetRandomInt(); // get random

            // setup collision
            b2BodyDef cellDef = b2DefaultBodyDef();
            cellDef.type = b2_staticBody;
            cellDef.position = b2Vec2{((float)(x * CELL_SIZE) + (int)(CELL_SIZE / 2.0f)),(float)(y * CELL_SIZE)  + (int)(CELL_SIZE / 2.0f)};
            // cellDef.position.y += CELL_SIZE;

            // set physics
            b2BodyId body = b2CreateBody(worldId,&cellDef);
            b2Polygon cellBox = b2MakeBox(CELL_SIZE * 0.5f, CELL_SIZE * 0.5f);
            b2ShapeDef shapeDef = b2DefaultShapeDef();
            b2ShapeId shapeId = b2CreatePolygonShape(body,&shapeDef,&cellBox);

            map[index].def = cellDef;
            map[index].body = body;
            map[index].shape = shapeId;

            // bombs radio
            if(random <= 30)
            {
                map[index].isBomb = true;
            }
            else
            {
                map[index].isBomb = false;
            }

            map[index].state = State::Close;
        }
    }


    float f = 0.0f;
    Timer time;
    while(!WindowShouldClose())
    {
        /*############################################################
        #         Draw to the render texture
        ############################################################*/
        BeginTextureMode(target);
        BeginMode2D(camera);
        ClearBackground(BLACK);

        // time.Update();
        // f += GetFrameTime();
        // std::cout<<f<<" "<< time.getIsTimeUp() <<std::endl;

            Animation();

            // INFO: Update
            for(int i = 0; i < (int)map.size(); i++)
            {
                glm::vec2 mouse = GetMousePositionFromScreen();
                bool isHovered = b2Shape_TestPoint(map[i].shape,b2Vec2{mouse.x,mouse.y});
                if(isHovered)
                {
                    currentCell = GetCellFromPosition(map[i].position);
                    break;
                }
            }

            // NOTE: Click to open cell
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if(isControlDisable == false)
                {
                    // if not currently animating
                    Open(currentCell);
                }
            }

            // INFO: Renderer
            for(int i = 0; i < (int)map.size(); i++)
            {

                DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,DARKGRAY);
                if(map[i].isBomb == true)
                {
                    DrawTextEx(font,"B",(Vector2){(float)map[i].position.x,(float)map[i].position.y},CELL_SIZE,0.0f,RED);
                    // DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,bomb);
                }
                else if(map[i].state == State::Close)
                {
                    DrawTexturePro(texture,(Rectangle){CELL_SIZE,0,CELL_SIZE,CELL_SIZE},(Rectangle){(float)map[i].position.x,(float)map[i].position.y,CELL_SIZE,CELL_SIZE},(Vector2){0,0},0,WHITE);
                    // DrawTexturePro(texture,(Rectangle){0,0,CELL_SIZE,CELL_SIZE},(Rectangle){(float)map[i].position.x,(float)map[i].position.y,CELL_SIZE,CELL_SIZE},(Vector2){0,0},0,WHITE);

                    // DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,BLACK);
                }
                else if(map[i].state == State::Opened)
                {
                    if(map[i].aniState == AnimationState::Played)
                    {
                        std::string number = std::to_string(map[i].numberBombs);
                        DrawTextEx(font,number.c_str(),(Vector2){(float)map[i].position.x,(float)map[i].position.y},CELL_SIZE,0.0f,WHITE);
                    }
                    else
                    {
                        DrawTexturePro(texture,(Rectangle){CELL_SIZE,0,CELL_SIZE,CELL_SIZE},(Rectangle){(float)map[i].position.x,(float)map[i].position.y,CELL_SIZE,CELL_SIZE},(Vector2){0,0},0,WHITE);
                    }
                }
            }


             auto pos = currentCell;
             int x = static_cast<int>(pos.x);
             int y = static_cast<int>(pos.y);

             std::string str = std::to_string(GetMousePositionFromScreen().x) + " , " + std::to_string(GetMousePositionFromScreen().y);
             // std::string str = std::to_string(x) + " , " + std::to_string(y);
             // DrawRectangle(0,0,CELL_SIZE,CELL_SIZE,DARKGRAY);
             DrawTextEx(font,str.c_str(),(Vector2){0,0},CELL_SIZE,0.0f,GREEN);
             // DrawTextEx(font,str.c_str(),(Vector2){0,0},CELL_SIZE,0.0f,GREEN);



        EndTextureMode();
        EndMode2D();



        /*############################################################
        #         Draw to the render texture to the screen
        ############################################################*/
        BeginDrawing();
        ClearBackground(BLACK);

        DrawTexturePro(
                target.texture,
                (Rectangle){0,0,(float)target.texture.width,-(float)target.texture.height}, // Source (flipped)
                (Rectangle){0,0,(float)window.x,window.y},                                  // Destination
                (Vector2){0,0},                                                             // Origin
                0.0f,                                                                       // Rotation
                WHITE);
        EndDrawing();

        // int sw = GetScreenWidth();
        // int sh = GetScreenHeight();
        // int rw = GetRenderWidth();
        // int rh = GetRenderHeight();
        // Vector2 dpi = GetWindowScaleDPI();
        // TraceLog(LOG_INFO, "Screen=%dx%d Render=%dx%d DPI=(%.2f, %.2f)", sw, sh, rw, rh, dpi.x, dpi.y);
    }


    return 0;
}

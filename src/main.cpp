#include <iostream>
#include <cstdlib>
#include <random>

#include <raylib.h>
#include <glm/glm.hpp>
#include <box2d/box2d.h>

struct Cell;

// random
// std::random_device rd;
constexpr unsigned int kSeed = 12345u; // 固定したいシード値
std::mt19937 gen(kSeed);
// std::mt19937 gen(rd());

std::uniform_int_distribution<int> dice(0,100);

// get random int in range is min <= max
int GetRandomInt()
{
    return dice(gen);
}


const int CELL_SIZE = 8;                            // cell size

const Vector2 window = {(float)1440,(float)1440};   // 4K window size
//const Vector2 window = {(float)720,(float)720};   // window size

const Vector2 screen = {(float)256,(float)256};     // render texture size

std::vector<Cell> map;                      // stage data
std::vector<glm::ivec2> stack;              // stack data
glm::ivec2 currentCell = glm::ivec2(0,0);   // current cell

struct Cell
{
    glm::ivec2 position = glm::ivec2(0,0);

    bool isOpened = false;  // is opened
    bool isBomb = false;    // is bomb cell

    int numberBombs = 0;    // number of bombs

    // physics
    b2BodyDef def;
    b2BodyId body;
    b2ShapeId shape;

    Color debug;

    bool isOpened_Mark= false; // is opened mark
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
    int index = (cell.y * (int)(screen.x / CELL_SIZE)) + cell.x;

    if( (index < 0) || (index >= map.size()) )
    {
        std::cout<<"Error map is out of range :     " << cell.x <<" , "<<cell.y <<std::endl;
        return NULL;
    }


    // std::cout<<"cell :     " << cell.x <<" , "<<cell.y <<std::endl;
    // std::cout<<"index :     " << map.at(index).position.x / CELL_SIZE <<" , "<<map.at(index).position.y / CELL_SIZE <<std::endl;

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


// get bombs total in around cell
int GetBombsAroundCell(const glm::ivec2 cell)
{
    int bombs = 0;          // bombs count
    for(int i = 0; i < checkArea.size(); i++)
    {
        Cell *current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));

        // map is out of range
        if((current == NULL) || (current->isOpened == true))
        {
            continue;
        }

        if(current->isBomb == true)
        {
            bombs++;
        }
    }

    return bombs;
}

// check if bomb or oepned cell is around the cell
bool CheckEmptyArea(const glm::ivec2 cell)
{
    int bombs = 0;  // bombs count
    Cell *current = NULL;

    for(int i = 0; i < checkArea.size(); i++)
    {
         current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));

        // map is out of range
        if(current == NULL)
        {
            continue;
        }

        if(current->isBomb == true)
        {
            bombs++;
        }
    }

    if(bombs != 0)
    {
        current->numberBombs = bombs;
        return false;
    }

    return true;
}



// add cell to stack
void AddAroundCellsToStack(const glm::ivec2 cell)
{
    int bombs = 0;  // bombs count

    for(int i = 0; i < checkArea.size(); i++)
    {
        Cell *current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));  // get cell data

        // map is out of range
        if(current == NULL)
        {
            continue;
        }

        // add stack
        if(current->isOpened_Mark == true)
        {
            current->isOpened_Mark = false; // mark reset
            stack.push_back(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));
        }
    }
}

// set opened cell around the cell
void SetCellOpenedAround(const glm::ivec2 cell)
{
    for(int i = 0; i < checkArea.size(); i++)
    {
        Cell *current = GetCell(cell + glm::ivec2(checkArea[i].x,checkArea[i].y));  // get cell data

        // map is out of range
        if(current == NULL)
        {
            continue;
        }

        if(current->isOpened == false)
        {
            current->isOpened_Mark = true;  // opened mark

            current->isBomb = false;        // not bomb
            current->isOpened = true;       // opened
        }
    }
}

// map array count is 1024
void OpenCell(const glm::ivec2 cell)
{
    Cell *current = NULL;   // selected cell

    GetCell(cell)->isOpened = true; // click cell is opened  NOTE: this line is test code
    if(CheckEmptyArea(cell) == true)
    {
        // if all around cell is eompty.
        SetCellOpenedAround(cell);      // around cell is opened
        AddAroundCellsToStack(cell);    // add to stack
    }

    stack.clear(); // clear stack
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
    Camera2D camera = { };                      // init camera
    camera.target = (Vector2){0.0f,0.0f};       // center
    camera.offset = (Vector2({0.0f,0.0f}));     // offset
    camera.rotation = 0.0f;                     // rotation
    camera.zoom = 1.0f;                         // zoom

    // Collision
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = b2Vec2{0.0f,0.0f};
    b2WorldId worldId = b2CreateWorld(&worldDef);

    // INFO: Initialize
    map.resize( (int)((screen.x * screen.y) / (CELL_SIZE * CELL_SIZE)) );

    // std::cout<<"cell count: "<<(int)((screen.x * screen.y) / (CELL_SIZE * CELL_SIZE))<<std::endl;

    for(int y = 0; y < (screen.y / (CELL_SIZE)); y++)
    {
        for(int x = 0; x < (screen.x / (CELL_SIZE)); x++)
        {
            int index = (y * (int)(screen.x / CELL_SIZE)) + x;
            map[index].position = glm::ivec2(x * CELL_SIZE,y * CELL_SIZE);

            int random = GetRandomInt(); // get random

            // setup collision
            b2BodyDef cellDef = b2DefaultBodyDef();
            cellDef.position = b2Vec2{((float)(x * CELL_SIZE) + (int)(CELL_SIZE / 2.0f)),(float)(y * CELL_SIZE)  + (int)(CELL_SIZE / 2.0f)};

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

            map[index].isOpened = false;
        }
    }




    while(!WindowShouldClose())
    {
        /*############################################################
        #         Draw to the render texture
        ############################################################ */
        BeginTextureMode(target);
        BeginMode2D(camera);
        ClearBackground(BLACK);

            // INFO: Update
            for(int i = 0; i < map.size(); i++)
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
                // std::cout<<"currentCell: "<<currentCell.x<<","<<currentCell.y<<std::endl;
                OpenCell(currentCell);
            }


            // INFO: Renderer
            for(int i = 0; i < map.size(); i++)
            {

                DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,DARKGRAY);
                if(map[i].isBomb == true)
                {
                    DrawTextEx(font,"B",(Vector2){(float)map[i].position.x,(float)map[i].position.y},CELL_SIZE,0.0f,WHITE);
                    // DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,bomb);
                }
                else if(map[i].isOpened == false)
                {
                    DrawTexturePro(texture,(Rectangle){0,0,CELL_SIZE,CELL_SIZE},(Rectangle){(float)map[i].position.x,(float)map[i].position.y,CELL_SIZE,CELL_SIZE},(Vector2){0,0},0,WHITE);
                    // DrawRectangle(map[i].position.x,map[i].position.y,CELL_SIZE,CELL_SIZE,BLACK);
                }
                else if(map[i].isOpened == true)
                {
                    std::string number = std::to_string(map[i].numberBombs);
                    DrawTextEx(font,number.c_str(),(Vector2){(float)map[i].position.x,(float)map[i].position.y},CELL_SIZE,0.0f,WHITE);
                }
            }

        EndTextureMode();
        EndMode2D();



        /*############################################################
        #         Draw to the render texture to the screen
        ############################################################ */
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

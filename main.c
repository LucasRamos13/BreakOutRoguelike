/*******************************************************************************************
*
*   BreakOut Roguelike
*
*   Breakout with roguelike progression, written in C with raylib.
*   Level layouts are loaded from resources/Stages/, the top 5 scores are kept in
*   highscores.bin and the user settings in settings.txt (both created at runtime).
*
*   raylib is licensed under an unmodified zlib/libpng license (see raylib.h).
*
********************************************************************************************/

#include "raylib.h"
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h> //Something native to raylib, creatde automatically in the blank project
#endif

//----------------------------------------------------------------------------------
//Highscore Struct
typedef struct tipo_score
{
 char nome[40];
 int score;
} TIPO_SCORE;


//----------------------------------------------------------------------------------
// Local Variables Definition (local to this module)
//----------------------------------------------------------------------------------

Camera camera = { 0 };

#define MAX_COLUMN              10    //Max columns and lines to the game default matrix, mainly for editing and testing
#define MAX_LINES               5
#define MAX_INPUT_CHARS         20    //Max name length

//Variables are in use order, with all parts used in the same function being together
int       screen_width        = 640  ;
int       screen_height       = 360  ;
int       menu_status         = 0    ; //Use may vary from menu to menu, just storage of different menu statuses
int       game_status         = 0    ; //storage of different game statuses (like which menu is selected) 
int       player_position     = -57  ; //Written as a modifier from center
Vector2   ball_position       = {0,0};
Vector2   grace_ball_pos      = {0,0};
Vector2   ball_speed          = {0,0};
float     speed               = 5    ;
int       dec_time_counter    = 0    ;
float     dec_time            = 0    ; //Timer for decorations and such (like the rotation degrees of text)
float     timer               = 0    ;
int       aux_bool            = 0    ; //auxiliar bool, only temporary but important to not reset after every frame
int       current_frame       = 0    ; //for animating purposes
int       End_Program         = 0    ; //Easy bool to end program while ensure progress is saved
int       Transition          = 0    ; //Store the next screen for transitions ( to make them in the main menu, mainly because it's easier to count frames in a loop )
Music     Music1                     ;
Music     Music2                     ;
Music     Music3                     ;
Music     MusicDeath                 ;
Sound     CollisionSound             ;
Sound     Select_Sound               ;
Sound     Hit_Sound                  ;
Sound     Win_Sound                  ;
Sound     Damage_Sound               ;
Texture2D ChangeScreenAnimation      ;
Texture2D Base_Map_Texture           ;
Texture2D Leaderboard_Icons          ;
Texture2D Hearts_Texture             ;
Texture2D Map_Icons                  ;
Texture2D Boss_Icon                  ;
Image     Game_Icon                  ;
char      settings[5] = "20110"      ;
int       ScreenRes=2, MouseCtrl=0, BgMusic=1, BreakSounds=1, Fullscreen=0;
int       Map_Vector[10] = {2, 3, 3, 1, 3, 3, 2, 3, 1, 3}; //(map going left-up to down-right): (0 = battle icon) (1 = loot icon) (2 = random icon) (3 = star icon)
char      Current_Game_Matrix[MAX_LINES+1][MAX_COLUMN+1];
#define HIGHSCORE_COUNT 5
#define HIGHSCORES_FILE "highscores.bin"
TIPO_SCORE highscores[HIGHSCORE_COUNT];
char      name[MAX_INPUT_CHARS+1]    ;      // Name input + '/0'
int       letterCount = 0            ;      // counter for name input

//Players status
const int max_health    = 3          ;
int health              = 3          ;
int current_level       = 0          ;
int score               = 0          ;
int map_position        = 0          ;
int game_time           = 0          ;
int game_speed          = 0          ;

    /*Game States ( Starts with 0 ) 
                {   0 = Main Menu      }
                {   1 = Settings       }
                {   2 = Map            }
                {   3 = Leaderboards   }
                {   4 = Play Game      }
    */

//----------------------------------------------------------------------------------
// Local Functions Declaration
//----------------------------------------------------------------------------------

static void UpdateDrawFrame  (void);                     // Update and draw one frame
static void Draw_Main_Menu   (void);                     // Draw the Main Menu
static void New_Game         (void);                     // Creates a New game and calls Load Game
static void Load_Game        (void);                     // Loads the savefiles
static void Save_Game        (void);                     // Saves the current game
static void change_screen    (void);                     // Next frame in transition animation
static void Draw_Settings    (void);                     // Draw Settings screen
static void Load_Settings    (void);                     // Load settings files
static void Draw_Map         (void);                     // Draw saved map
static void Draw_Game        (void);                     // Draw the main game
static void Draw_Leaderboards(void);                     // Draw leaderboards
static void Next_matrix      (int map_position);         // Generates a new matrix for next stage
static void Save_Settings    (char ScreenRes, char MouseCtrl, char BgMusic, char BreakSounds, char Fullscreen);   // Save all settings in settings file
static int  Check_Button     (Rectangle current_button); // Check ball and mouse collision of specified button or rectangle (MENU-ONLU, as we don't want the in-game blocks to be destroyed by clicking)
static void Load_Highscores  (TIPO_SCORE arr[]);         // Load Highscores from archive
static void Insert_Highscore (TIPO_SCORE arr[], const char *name, int score); // Insert a score keeping the table sorted
static void Save_Highscores  (const TIPO_SCORE arr[]);   // Save Highscores to archive
static void Block_Effects    (int block_code);           // Verify and execute special block effects depending on map

//----------------------------------------------------------------------------------
// Main entry point
//----------------------------------------------------------------------------------

int main() 
{
    // Initialization
    //--------------------------------------------------------------------------------------

    InitWindow(screen_width, screen_height, "BREAKOUT - Lucas e Yan")                   ;
    InitAudioDevice()                                                                   ;
    
    camera.position       = (Vector3){ 10.0f, 10.0f, 8.0f }                             ;
    camera.target         = (Vector3){  0.0f,  0.0f, 0.0f }                             ;
    camera.up             = (Vector3){  0.0f,  1.0f, 0.0f }                             ;
    camera.fovy           = 60.0f                                                       ;
    camera.projection     = CAMERA_PERSPECTIVE                                          ;
    Music1                = LoadMusicStream  ("resources/Sounds/Music1.wav")            ;
    Music2                = LoadMusicStream  ("resources/Sounds/Music2.wav")            ;
    Music3                = LoadMusicStream  ("resources/Sounds/Music3.wav")            ;
    MusicDeath            = LoadMusicStream  ("resources/Sounds/DeathMusic.wav")        ;
    Game_Icon             = LoadImage  ("resources/Visuals/BreakoutIco.png")            ;
    Select_Sound          = LoadSound  ("resources/Sounds/blipSelect.wav"  )            ;
    Hit_Sound             = LoadSound  ("resources/Sounds/hit.wav"         )            ;
    Damage_Sound          = LoadSound  ("resources/Sounds/damage.wav"      )            ;
    CollisionSound        = LoadSound  ("resources/Sounds/CollisionSnd.wav")            ;
    Win_Sound             = LoadSound  ("resources/Sounds/WinSound.wav"    )            ;
    ChangeScreenAnimation = LoadTexture("resources/Visuals/Screen_Change_Animation.png");
    Base_Map_Texture      = LoadTexture("resources/Visuals/BreakoutMap.png")            ;
    Hearts_Texture        = LoadTexture("resources/Visuals/Heart.png"      )            ;
    Map_Icons             = LoadTexture("resources/Visuals/MapIcons.png"   )            ;
    Boss_Icon             = LoadTexture("resources/Visuals/BossIcon.png"   )            ;
    Leaderboard_Icons     = LoadTexture("resources/Visuals/LeaderboardsIcons.png")      ;

    if (access("settings.txt", F_OK) == 0) {
        Load_Settings  ()                           ;
        screen_width = (ScreenRes+3) * 800 * 0.2    ;
        screen_height= (ScreenRes+3) * 450 * 0.2    ;
        SetWindowSize  (screen_width, screen_height); 
        speed        = (int)screen_width/128        ;
    }

    #if defined(PLATFORM_DESKTOP)
        SetWindowIcon(Game_Icon);
    #endif
    SetCameraMode(camera, CAMERA_ORBITAL);

    srand(time(NULL));
    //--------------------------------------------------------------------------------------

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
#else
    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second
    //--------------------------------------------------------------------------------------

    // Main game loop
    if(BgMusic){
                PlayMusicStream(Music1);
    }
    while (!WindowShouldClose() && !End_Program)    // Detect window close button or ESC key
    {
        UpdateMusicStream(Music1)    ;
        UpdateMusicStream(Music2)    ;
        UpdateMusicStream(Music3)    ;
        UpdateMusicStream(MusicDeath);
        UpdateDrawFrame  ()          ;
    }
#endif

    //Unloading
    UnloadMusicStream(      Music1     );
    UnloadMusicStream(      Music2     );
    UnloadMusicStream(      Music3     );
    UnloadMusicStream(    MusicDeath   );
    UnloadImage  (      Game_Icon      );
    UnloadTexture(   Base_Map_Texture  );
    UnloadTexture(ChangeScreenAnimation);
    UnloadTexture(    Hearts_Texture   );
    UnloadTexture(  Leaderboard_Icons  );
    UnloadTexture(      Map_Icons      );
    UnloadTexture(      Boss_Icon      );
    UnloadSound  (   CollisionSound    );
    UnloadSound  (     Select_Sound    );
    UnloadSound  (      Hit_Sound      );
    UnloadSound  (      Win_Sound      );
    UnloadSound  (     Damage_Sound    );

    // Save the game
    //--------------------------------------------------------------------------------------
    Save_Game();

    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseAudioDevice();
    CloseWindow();                  // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}

// Update and draw game frame
static void UpdateDrawFrame(void)
{
    // Update
    //----------------------------------------------------------------------------------


    // Draw
    //----------------------------------------------------------------------------------
    BeginDrawing();

        //Draw_Blocks();
        //printf("Game Status: %c\nMenu Status: %c", game_status+'0', menu_status+'0');
        if (game_status == 0){
            Draw_Main_Menu   ();
        }
        if (game_status == 1){
            Draw_Settings    ();
        }
        if (game_status == 2){
            Draw_Map         ();
        }
        if (game_status == 3){
            Draw_Leaderboards();
        }
        if (game_status == 4){
            Draw_Game();
        }

    EndDrawing();
    //----------------------------------------------------------------------------------
}

void Draw_Main_Menu(){

    //Constants for easier edit
    
    const int buttons_offset_x = screen_width/64     ;
    const int buttons_offset_y = screen_height/16    ;
    const int button_width     = 2.8*screen_width/16 ;
    const int button_height    = screen_height/9     ;
    const int player_width     = screen_width/7      ;
    const int player_height    = screen_height/27    ;
    const int ball_radius      = player_height/2     ;
    //--------------------------------------------------------------------------------------------------

    //Set fixed rectangles (buttons and gamebox)

    Rectangle Game_Box         = {0, 0, screen_width, screen_height}                                                       ;
    Rectangle New_Game_Button  = {buttons_offset_x                         , buttons_offset_y, button_width, button_height};
    Rectangle Load_Game_Button = {buttons_offset_x + (screen_width/5)      , buttons_offset_y, button_width, button_height};
    Rectangle Leaderbrd_button = {buttons_offset_x + ((screen_width/5) * 2), buttons_offset_y, button_width, button_height};
    Rectangle Settings_Button  = {buttons_offset_x + ((screen_width/5) * 3), buttons_offset_y, button_width, button_height};
    Rectangle Exit_Button      = {buttons_offset_x + ((screen_width/5) * 4), buttons_offset_y, button_width, button_height};


    ClearBackground(RAYWHITE); //Clear things not being draw int he current frame (deletes the frames before)

    //Draws the buttons (rounded with 0.5, also draw the gamebox) and the button text
    DrawRectangleRounded(New_Game_Button,  0.5, 1, (Color){ 150, 150, 150, 255 } )                                                                        ;
        DrawText("New Game",    buttons_offset_x + (button_width/14), buttons_offset_y+(button_height/4), (int)screen_width/28.57, BLACK)                 ;

    if (access("Current_save.txt", F_OK) == 0) {
        DrawRectangleRounded(Load_Game_Button, 0.5, 1, (Color){ 150, 150, 150, 255 } )                                                                    ;
    }else{
        DrawRectangleRounded(Load_Game_Button, 0.5, 1, (Color){ 75 , 75 , 75 , 255 } )                                                                    ;
    }
        DrawText("Load Game",   buttons_offset_x + (screen_width/5)+(button_width/20), buttons_offset_y+(button_height/4), (int)screen_width/31, BLACK)   ;

    DrawRectangleRounded(Leaderbrd_button, 0.5, 1, (Color){ 150, 150, 150, 255 } )                                                                        ;
        DrawText("Leaderboard", buttons_offset_x + (screen_width/5)*2+(button_width/30), buttons_offset_y+(button_height/3), (int)screen_width/40, BLACK) ;

    DrawRectangleRounded(Settings_Button,  0.5, 1, (Color){ 100, 100, 100, 255 } )                                                                        ;
        DrawText("Settings",    buttons_offset_x + ((screen_width/5)*3)+(button_width/12), buttons_offset_y+(button_height/4), (int)screen_width/28.57, BLACK);

    DrawRectangleRounded(Exit_Button,      0.5, 1, (Color){ 200,  21,  35, 255 } )                                                                        ;
        DrawText("Exit",        buttons_offset_x + ((screen_width/5)*4)+((button_width/14)*4), buttons_offset_y+(button_height/6), (int)screen_width/22.85, BLACK);

    //Technical stuff, maybe remove later? dunno. Draws fps and ball coordinates
    DrawRectangleLinesEx(Game_Box, 5, BLACK);
    DrawFPS(10, 10)                         ;
    char temp[16], temp2[16]                ;
    snprintf(temp,  sizeof(temp),  "%d", (int)ball_position.x);
    snprintf(temp2, sizeof(temp2), "%d", (int)ball_position.y);
    DrawText(temp,  150, 10, 25, BLUE)      ;
    DrawText(",",   190, 10, 25, BLUE)      ;
    DrawText(temp2, 200, 10, 25, BLUE)      ;
    //--------------------------------------------------------------------------------------------------
    
    /*Menu States ( Starts with 0 ) 
                {   0 = Freeze  (just started)      }
                {   1 = Playing (space pressed)     }
                {   2 = Transition (play animation) } It's better to use transitions only to/from the main menu, as edits while 'in game' stop game flow and can be done easier with save and load 
                {   3 = Overwrite save confirmation }
    */
    if (menu_status == 0){ // Freeze state: Menu just started, show the center text and make the ball only move to go with the plataform

        DrawTextPro(GetFontDefault(), "Press [SPACE] to start", (Vector2){((screen_width/2) - (screen_width/3.2)), screen_height/2}, (Vector2){0,0}, dec_time, (screen_width/19.04) - (dec_time), 1.5, BLACK);
        
        //Makes the ball follow the plataform (with a delay because... fancy?)
        ball_position = (Vector2){(screen_width/2)+player_position+(player_width/2), screen_height - 2*buttons_offset_y};

        //Makes the center text move and rotate slightly ABSOLUTELY BECAUSE FANCY
        if(dec_time_counter >= 0){
            dec_time_counter++         ;
            dec_time = dec_time  +  0.1;
            if(dec_time_counter  == 20){
                dec_time_counter = -1  ;
            }
        }
        if(dec_time_counter < 0){
            dec_time_counter--         ;
            dec_time = dec_time  -  0.1;
            if(dec_time_counter  == -21){
                dec_time_counter =  0  ;
            }
        }
    }
    //--------------------------------------------------------------------------------------------------

    if (menu_status == 1){ // Playing state: Player pressed space, calculate movement and collision
        
        ball_position.x  += ball_speed.x * (int)screen_width/800;
        ball_position.y  -= ball_speed.y * (int)screen_width/800;

        //Game box "collision" for easier edit later and better menu use
        if(ball_position.x < 5 || ball_position.x > screen_width - 5){
            ball_speed.x *= -1;
        }
        if(ball_position.y < 5 || ball_position.y > screen_height - 5){
            ball_speed.y *= -1;
        }

        //Button-ball collision detection
            //New-game button collision and function
        if(Check_Button(New_Game_Button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            ball_speed.y *= -1;
            ball_speed.x *= -1;
            menu_status   =  3;
            game_time     = 0;
            game_speed    = 0;
        }
            //Load-game button collision and function
        if(Check_Button(Load_Game_Button)){
            if (access("Current_save.txt", F_OK) == 0) {
                if(BreakSounds){
                PlaySound(CollisionSound);
                }
                ball_speed.y *= -1;
                ball_speed.x *= -1;
                Load_Game()       ;
                menu_status   =  2;
                Transition    =  2;
                game_time     =  0;
                game_speed    =  0;
            }
        }
            //Leaderboards button collision and function
        if(Check_Button(Leaderbrd_button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            ball_speed.y *= -1;
            ball_speed.x *= -1;
            menu_status   =  2;
            Transition    =  3;
        }
            //Settings button collision and function
        if(Check_Button(Settings_Button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            ball_speed.y *= -1;
            ball_speed.x *= -1;
            menu_status   =  2;
            Transition    =  1;
        }
            //Exit button collision and function
        if(Check_Button(Exit_Button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            End_Program = 1          ;
        }
    }
    //--------------------------------------------------------------------------------------------------

    if (menu_status == 2){ // Transition state: Using main menu to create a transition to this or other screens (store in 'Transition' variable)
        SetMusicVolume(Music1, 0);
        change_screen()          ;
        if(current_frame == 31){
            game_status   = Transition;
            current_frame = 0;
            timer         = 0;
            menu_status   = 0;
            if(BgMusic){
                PlayMusicStream(Music1)  ;
                SetMusicVolume(Music1, 1);
            }
        }
    }

    //--------------------------------------------------------------------------------------------------
    
    if (menu_status == 3 || menu_status == 4){ // Confirmation state and playing confirmation state: Verify savefile existence, then show overwrite message and procede by the answer 
        FILE *save;
        Rectangle message_background = {0.75*screen_width/3.5, 3*screen_height/8, screen_width/1.75, screen_height/4};
        DrawRectangleRounded(message_background,  0.5, 1, (Color){ 150, 150, 150, 255 });

        DrawText("You already have a concurrent save. Overwrite it?", 0.9*screen_width/3.8,  4*screen_height/10, (int)screen_width/45, BLACK);

        Rectangle yes_button = {((1.3*screen_width/4.6)), screen_height/2, screen_width/12, screen_height/16};
        DrawRectangleRounded(yes_button,  0.5, 1, (Color){ 100, 100, 100, 255 });
        DrawText("YES", 1.475*screen_width/4.95, screen_height/1.95, (int)screen_width/35, BLACK);

        Rectangle no_button = {1.25*screen_width/2, screen_height/2, screen_width/12, screen_height/16};
        DrawRectangleRounded(no_button,  0.5, 1, (Color){ 100, 100, 100, 255 });
        DrawText("NO", 1.3*screen_width/2, screen_height/1.95, (int)screen_width/35, BLACK);

        if (access("Current_save.txt", F_OK) != 0) {
            save = fopen("Current_save.txt", "w");
            fclose(save);
        }

        if(menu_status == 3){
            //Makes the ball follow the plataform (with a delay because... fancy?)
            ball_position = (Vector2){(screen_width/2)+player_position+(player_width/2), screen_height - 2*buttons_offset_y};
        }else{
            //Makes the ball move freely
            ball_position.x  += ball_speed.x;
            ball_position.y  -= ball_speed.y;
        }

        //Game box "collision" for easier edit later and better menu use
        if(ball_position.x < 5 || ball_position.x > screen_width - 5){
            ball_speed.x *= -1;
        }
        if(ball_position.y < 5 || ball_position.y > screen_height - 5){
            ball_speed.y *= -1;
        }

        //Answers collision and effect
        if(Check_Button(yes_button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            ball_speed.y *= -1;
            ball_speed.x *= -1;
            New_Game()        ;
            menu_status   =  2;
            Transition    =  2;
        }
        if(Check_Button(no_button)){
            if(BreakSounds){
                PlaySound(CollisionSound);
            }
            ball_speed.y *= -1;
            ball_speed.x *= -1;
            menu_status   =  0;
        }

    }
    
    //--------------------------------------------------------------------------------------------------

    //Player actions
        
        //Check if the game should start (space)
    if(IsKeyPressed(KEY_SPACE)  || (MouseCtrl && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))){
        if(menu_status == 0){
            menu_status = 1;
            ball_speed  = (Vector2){(rand()%2) - 1, 6}; //Just a slightly random movement for fun purposes
        }
        if(menu_status == 3){
            menu_status = 4;
            ball_speed  = (Vector2){(rand()%2) - 1, 6}; //Just a slightly random movement for fun purposes
        }
    }

        //Movement (position is dealt by sum with half the width of the screen)
    if(menu_status != 2){
    Vector2 mousePos = GetMousePosition();
        //move right
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) || (MouseCtrl && mousePos.x - (screen_width/2) - player_width/2 > player_position)){

        if ((screen_width/2)+player_position+player_width < screen_width-5){
            player_position =      player_position + speed       ;
        }else{
            player_position = (screen_width/2) - player_width - 5;
        }
    }
        //move left
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) || (MouseCtrl && mousePos.x - (screen_width/2) - player_width/2 < player_position)){

        if ((screen_width/2)+player_position > speed + speed){
            player_position = player_position - speed;
        }else{
            player_position =   speed - (screen_width/2) ;
        }
    }
    
    //Draw player plataform and ball
    Rectangle Player = {(screen_width/2)+player_position, screen_height - buttons_offset_y, player_width, player_height};
    DrawRectangleRounded(Player, 0.5, 1, (Color){ 150,  150,  150, 255 } );

    DrawCircleV(ball_position, ball_radius, BLACK);
    }
    
}
//--------------------------------------------------------------------------------------------------

//Save the settings in 'settings.txt'
void Save_Settings(char ScreenRes, char MouseCtrl, char BgMusic, char BreakSounds, char Fullscreen){
    FILE *file;
    file = fopen("settings.txt", "w");
    fputc(ScreenRes  , file);
    fputc(MouseCtrl  , file);
    fputc(BgMusic    , file);
    fputc(BreakSounds, file);
    fputc(Fullscreen , file);
    fclose(file);
}
//--------------------------------------------------------------------------------------------------

//Load the settings in 'settings.txt' already receive the data from int to char* by summing '0'
void Load_Settings(){
    FILE *file;
    file = fopen("settings.txt", "r");
    char aux = fgetc(file);
    ScreenRes   = aux - '0';
    aux = fgetc(file);
    MouseCtrl   = aux - '0';
    aux = fgetc(file);
    BgMusic     = aux - '0';
    aux = fgetc(file);
    BreakSounds = aux - '0';
    aux = fgetc(file);
    Fullscreen  = aux - '0';
    if(Fullscreen){
        ToggleFullscreen();
    }
    fclose(file);
}
//--------------------------------------------------------------------------------------------------

//Draw the settings menu and it's functions
void Draw_Settings(){

    ClearBackground(RAYWHITE); //Clear previous frames

    //Sets all the buttons
    Rectangle ScreenRes_button1  = {screen_width/2  ,                           (screen_height/20)     , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle ScreenRes_button2  = {screen_width/2  +  screen_width/4.2       , (screen_height/20)     , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle MouseCtrl_button   = {screen_width/2  , (screen_height/32)      + (screen_height/20) * 2 , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle BgMusic_button     = {screen_width/2  , (screen_height/32) * 2  + (screen_height/20) * 3 , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle BreakSounds_button = {screen_width/2  , (screen_height/32) * 3  + (screen_height/20) * 4 , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle Fullscreen_button  = {screen_width/2  , (screen_height/32) * 4  + (screen_height/20) * 5 , (int)screen_width/30 , (int)  screen_width/30};
    Rectangle Exit_button        = {         20     ,      screen_height-(screen_height/10) - 5        , (int)screen_width/4.4, (int)5+screen_width/30};

    //Draw all buttons and text
        //Resolution change buttons and current resolution text
    DrawRectangleRec(ScreenRes_button1 , GRAY);
        char resolution_text[12];
        sprintf(resolution_text, "%.0lf / %.0lf", (ScreenRes+3) * 800 * 0.2, (ScreenRes+3) * 450 * 0.2);
        DrawText(resolution_text, screen_width/2+(int)screen_width/30+10, (screen_height/20), (int)screen_width/30, BLACK);
    DrawRectangleRec(ScreenRes_button2 , GRAY);

        //Draw Mouse-controls button (gray if OFF, green if ON)
    if (MouseCtrl){
        DrawRectangleRec(MouseCtrl_button  , GREEN);
        DrawText("Enabled", screen_width/2 +screen_height/15,  (screen_height/32)  + (screen_height/20)*2, (int)screen_width/30, BLACK);
    }else{
        DrawRectangleRec(MouseCtrl_button  , GRAY );
        DrawText("Disabled", screen_width/2+screen_height/15,  (screen_height/32)  + (screen_height/20)*2, (int)screen_width/30, BLACK);
    }

        //Draw Background-music button (gray if OFF, green if ON)
    if (BgMusic){
        DrawRectangleRec(BgMusic_button    , GREEN);
        DrawText("Enabled", screen_width/2 +screen_height/15,  (screen_height/32)*2 +(screen_height/20)*3, (int)screen_width/30, BLACK);
    }else{
        DrawRectangleRec(BgMusic_button    , GRAY) ;
        DrawText("Disabled", screen_width/2+screen_height/15,  (screen_height/32)*2 +(screen_height/20)*3, (int)screen_width/30, BLACK);
    }

        //Draw Break-sounds button (gray if OFF, green if ON)
    if (BreakSounds){
        DrawRectangleRec(BreakSounds_button, GREEN);
        DrawText("Enabled", screen_width/2 +screen_height/15,  (screen_height/32)*3 +(screen_height/20)*4, (int)screen_width/30, BLACK);
    }else{
        DrawRectangleRec(BreakSounds_button, GRAY) ;
        DrawText("Disabled", screen_width/2+screen_height/15,  (screen_height/32)*3 +(screen_height/20)*4, (int)screen_width/30, BLACK);
    }

        //Draw Fullscreen button (gray if OFF, green if ON)
    if (Fullscreen){
        DrawRectangleRec(Fullscreen_button , GREEN);
        DrawText("Enabled", screen_width/2 +screen_height/15,  (screen_height/32)*4 +(screen_height/20)*5, (int)screen_width/30, BLACK);
    }else{
        DrawRectangleRec(Fullscreen_button , GRAY) ;
        DrawText("Disabled", screen_width/2+screen_height/15,  (screen_height/32)*4 +(screen_height/20)*5, (int)screen_width/30, BLACK);
    }

        //Draw Exit button
    DrawRectangleRec(Exit_button, GRAY)            ;

    //Draw settings explanation texts and Exit button text
    DrawText("Screen Resolution     : ", 25, 00                    + (screen_height/20)              , (int)screen_width/30, BLACK);
    DrawText("Mouse Controls        : ", 25, (screen_height/32)    + (screen_height/20) * 2          , (int)screen_width/30, BLACK);
    DrawText("Background Music     : " , 25, (screen_height/32)*2  + (screen_height/20) * 3          , (int)screen_width/30, BLACK);
    DrawText("Block Breaking Sound: "  , 25, (screen_height/32)*3  + (screen_height/20) * 4          , (int)screen_width/30, BLACK);
    DrawText("Fullscreen mode       : ", 25, (screen_height/32)*4  + (screen_height/20) * 5          , (int)screen_width/30, BLACK);
    DrawText("Save and Exit"           , 25,  screen_height        - (screen_height/10)              , (int)screen_width/32, BLACK);

    //Click verify to get button action
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        Vector2 mousePos = GetMousePosition(); //Get and save mouse position

        //Save, then back to main menu with transition
        if(CheckCollisionPointRec(mousePos, Exit_button)){
            char aux[5] = {ScreenRes+'0', MouseCtrl+'0', BgMusic+'0', BreakSounds+'0', Fullscreen+'0'};
            Save_Settings(aux[0], aux[1], aux[2] , aux[3], aux[4]);
            game_status = 0;
            menu_status = 2;
            Transition  = 0;
        }
        
        //Toggle Fullscreen
        if(CheckCollisionPointRec(mousePos, Fullscreen_button)){
            ToggleFullscreen();
            if (!Fullscreen){
                Fullscreen++  ;
            }else{
                Fullscreen--  ;
            }
        }

        //Toggle Background music
        if(CheckCollisionPointRec(mousePos, BgMusic_button)){
            if (!BgMusic){
                BgMusic++;
            }else{
                BgMusic--;
            }
        }

        //Toggle break collision
        if(CheckCollisionPointRec(mousePos, BreakSounds_button)){
            if (!BreakSounds){
                BreakSounds++;
            }else{
                BreakSounds--;
            }
        }

        //Toggle mouse controls
        if(CheckCollisionPointRec(mousePos, MouseCtrl_button)){
            if (!MouseCtrl){
                MouseCtrl++;
            }else{
                MouseCtrl--;
            }
        }

        //Sum and reduce resolution, then update the window
        if(CheckCollisionPointRec(mousePos, ScreenRes_button1)){
            if (ScreenRes>1){
                ScreenRes--;
            }
        }
        if(CheckCollisionPointRec(mousePos, ScreenRes_button2)){
            if (ScreenRes<9){
                ScreenRes++;
            }
        }
        screen_width = (ScreenRes+3) * 800 * 0.2  ;
        screen_height= (ScreenRes+3) * 450 * 0.2  ;
        SetWindowSize(screen_width, screen_height); 
        speed        = (int)screen_width/128      ;
    }
}
//--------------------------------------------------------------------------------------------------

//Draw the Map menu and it's functions
    void Draw_Map(){
    const int icon_quantity = 4;

    ClearBackground(BLACK); //Clear things not being draw int he current frame (deletes the frames before)
    DrawTexturePro(Base_Map_Texture, (Rectangle){0,0,1920,1080}, (Rectangle){0,0,screen_width,screen_height}, (Vector2){0,0}, 0, RAYWHITE);
    int i;
    int current_x=0, current_y=0;
    for(i=0;i<10;i++){
        //DRAW ICONS HERE (I picked the coordinates of the original image at 1920x1080 with a ruler)
        //(518, 300) {(838, 160), (838, 415)} {(1310, 160), (1310, 415)}
        //(518, 790) {(838, 682), (838, 925)} {(1310, 682), (1310, 925)}
        switch(i){
            case 0:
                current_x = (screen_width*615 /1920)-screen_width/10;
                current_y = (screen_height*390/1080)-screen_width/10;
                break;
            case 1:
                current_y = (screen_height*870/1080)-screen_width/10;
                break;
            case 2:
                current_x = (screen_width*935 /1920)-screen_width/10;
                current_y = (screen_height*250/1080)-screen_width/10;
                break;
            case 3:
            case 7:
                current_y = (screen_height*500/1080)-screen_width/10;
                break;
            case 4:
            case 8:
                current_y = (screen_height*770/1080)-screen_width/10;
                break;
            case 5:
            case 9:
                current_y = (screen_height*1015/1080)-screen_width/10;
                break;
            case 6:
                current_x = (screen_width*1405/1920)-screen_width/10;
                current_y = (screen_height*250/1080)-screen_width/10;
                break;
        }
        DrawTexturePro(Map_Icons,
         (Rectangle){0, (Map_Icons.height/icon_quantity)*Map_Vector[i], Map_Icons.width, Map_Icons.height/icon_quantity},
          (Rectangle){current_x,current_y,screen_width/10,screen_width/10},
           (Vector2){0,0},
            0,
             RAYWHITE);
    }
     
    //SPACE ACTION
    if(IsKeyPressed(KEY_SPACE)  || (MouseCtrl && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))){
        if(BreakSounds){
            PlaySound(Select_Sound);
        }
        game_status = 4        ;
        menu_status = 0        ;
    }
    if(BgMusic){
        StopMusicStream(Music1);
        PlayMusicStream(Music2);
    }
}
//--------------------------------------------------------------------------------------------------

//Draw the main game
void Draw_Game(){
    ClearBackground(BLACK);
    //status:
    int hud_x_offset  = 5;
    int hud_y_offset  = 5;
    char auxC[16] = "p"; // big enough for any int (was 1 byte: itoa overflowed it)
    int i, j;

    //Constants for easier edit
    
    const int block_offset_x   = screen_width/20     ;
    const int in_block_offset_x= screen_width/80     ;
    const int block_offset_y   = screen_height/12    ;
    const int in_block_offset_y= screen_height/64    ;
    const int block_width      = 7*screen_width/89   ;
    const int block_height     = screen_height/32    ;
    const int player_width     = screen_width/7      ;
    const int player_height    = screen_height/27    ;
    const int ball_radius      = player_height/2     ;

    Rectangle Player            = {(screen_width/2)+player_position, screen_height - block_offset_y, player_width, player_height};

    //Draw header background
    Rectangle HeaderBackground = {0,0,screen_width, screen_height/15};
    DrawRectangleRec(HeaderBackground, (Color){50,50,50,255});
    for(i=0;i<max_health;i++){ //Draws a red heart for every HP remaining and a black one for each one lost
        if(health-i > 0){
            DrawTexturePro(Hearts_Texture,
            (Rectangle){0, 0, Hearts_Texture.width, Hearts_Texture.height/2},
            (Rectangle){hud_x_offset+i*screen_width/35,hud_y_offset,screen_width/35,screen_width/35},
            (Vector2){0,0},
                0,
                RAYWHITE);
        }else{
            DrawTexturePro(Hearts_Texture,
            (Rectangle){0, (Hearts_Texture.height/2), Hearts_Texture.width, Hearts_Texture.height/2},
            (Rectangle){hud_x_offset+i*screen_width/35,hud_y_offset,screen_width/35,screen_width/35},
            (Vector2){0,0},
                0,
                RAYWHITE);
        }
    }
    //Draws current level
    snprintf(auxC, sizeof(auxC), "%d", current_level);
    DrawText("Level ", screen_width-screen_width/12, 10, (int)screen_width/50, RAYWHITE);
    DrawText(auxC, screen_width-screen_width/50, 10, (int)screen_width/50, RAYWHITE);

    //Draws score at middle of the screen
    snprintf(auxC, sizeof(auxC), "%d", score);
    if(score>0){
        DrawText(auxC, screen_width-screen_width/2-(int)screen_width/25, 5, (int)screen_width/40, YELLOW);
    }else{
        DrawText(auxC, screen_width-screen_width/2-(int)screen_width/25, 5, (int)screen_width/40, RED);
    }
    
    if(menu_status == 0){ball_position = (Vector2){0,0};}
    //Draws blocks using matrix for the respective color and calculate block collision together for faster processing
    int finished = 1;
    for(i=0;i<MAX_LINES;i++){
        for(j=0;j<MAX_COLUMN;j++){
            Rectangle block = {block_offset_x+(in_block_offset_x*j)+(block_width*j),
            block_offset_y+(in_block_offset_y*i)+(block_height*i),
            block_width,
            block_height};

            switch(Current_Game_Matrix[i][j]){
                    case 0:
                        break;
                    case 1:
                        DrawRectangleRec(block, (Color){255, 0, 0, 255});
                        break;
                    case 2:
                        DrawRectangleRec(block, (Color){0, 255,0 , 255});
                        break;
                    case 3:
                        DrawRectangleRec(block, (Color){0, 0, 255, 255});
                        break;
                    case 4:
                        DrawRectangleRec(block, (Color){255,255,0, 255});
                        break;
                    case 5:
                        DrawRectangleRec(block, (Color){255,0,255, 255});
                        break;
                }

            //--------------------------------------------------------------
            int should_score = 0;
            if(Current_Game_Matrix[i][j] != 0){//Block collision in 2 parts
                if(CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){block_offset_x+(in_block_offset_x*j)+(block_width*j),
                block_offset_y+(in_block_offset_y*i)+(block_height*i),
                block_width,
                1}) || CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){block_offset_x+(in_block_offset_x*j)+(block_width*j),
                block_offset_y+(in_block_offset_y*i)+(block_height*i)+block_height,
                block_width,
                1})){
                    Block_Effects(Current_Game_Matrix[i][j]);
                    ball_speed.y *= -1;
                    Current_Game_Matrix[i][j] = 0;
                    if(BreakSounds){
                        PlaySound(CollisionSound);
                    }
                    should_score = 1;
                }
                if(CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){block_offset_x+(in_block_offset_x*j)+(block_width*j),
                block_offset_y+(in_block_offset_y*i)+(block_height*i),
                1,
                block_height}) || CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){block_offset_x+(in_block_offset_x*j)+(block_width*j)+block_width,
                block_offset_y+(in_block_offset_y*i)+(block_height*i),
                1,
                block_height})){
                    Block_Effects(Current_Game_Matrix[i][j]);
                    ball_speed.x *= -1;
                    Current_Game_Matrix[i][j] = 0;
                    if(BreakSounds){
                        PlaySound(CollisionSound);
                    }
                    should_score = 1;
                }
                if(should_score){
                    score += 20;
                    should_score = 0;
                }
                finished = 0; //if any block is NOT destroyed (aka there is any block left) set the stage to not progress
            }
        }
    } 
    if(IsKeyDown(KEY_P) || (finished && menu_status != 4)){
        menu_status = 2;
        if(BreakSounds){
            PlaySound(Win_Sound);
        }
        if(current_level == 5){
            menu_status = 3;
            StopMusicStream(Music2);
        }
    }
    
    //--------------------------------------------------------------------------------------------------
    
    /*Menu States ( Starts with 0 ) 
                {   0 = Freeze  (just started)      }
                {   1 = Playing (space pressed)     }
                {   2 = Choosing next map           }
                {   3 = Dead x-x                    }
                {   4 = Playing next map selection  }
    */
    if (menu_status == 0 || menu_status == 2){ // Freeze state: Menu just started, show the center text and make the ball only move to go with the plataform

        DrawTextPro(GetFontDefault(), "Press [SPACE] to start", (Vector2){((screen_width/2) - (screen_width/3.2)), screen_height/2}, (Vector2){0,0}, -dec_time, (screen_width/19.04) - (dec_time), 1.5, GRAY);
        
        //Makes the ball follow the plataform (with a delay because... fancy?)
        ball_position = (Vector2){(screen_width/2)+player_position+(player_width/2), screen_height - 2*block_offset_y};

        //Makes the center text move and rotate slightly ABSOLUTELY BECAUSE FANCY
        if(dec_time_counter >= 0){
            dec_time_counter++         ;
            dec_time = dec_time  +  0.1;
            if(dec_time_counter  == 20){
                dec_time_counter = -1  ;
            }
        }
        if(dec_time_counter < 0){
            dec_time_counter--         ;
            dec_time = dec_time  -  0.1;
            if(dec_time_counter  == -21){
                dec_time_counter =  0  ;
            }
        }
    }
    
    //--------------------------------------------------------------------------------------------------

    if (menu_status == 1 || menu_status == 4){ // Playing state: Player pressed space, calculate movement and collision
        
        game_time += GetFrameTime()            ;
        if(game_time > 0.1){                   // makes game faster each 100 milliseconds
            game_time = 0.0                    ;
            game_speed++                            ;
        }

        ball_position.x  += (ball_speed.x * screen_width/800) + current_level*game_speed/600;
        ball_position.y  -= (ball_speed.y * screen_width/800) + current_level*game_speed/600;

        //Game box "collision" for easier edit later and better menu use
        if(ball_position.x < 5 || ball_position.x > screen_width - 5){
            ball_speed.x *= -1;
        }
        if(ball_position.y < screen_height/15){
            ball_speed.y *= -1;
        }
        if(ball_position.y > screen_height - 5){
            //receives damage
            if(BreakSounds){
                PlaySound(Damage_Sound);
            }
            health--;
            ClearBackground(RED);
            menu_status = 0;
            if(health <= 0){ // if player died from damage taken
                menu_status = 3;
                StopMusicStream(Music2);
                if(BgMusic){
                    PlayMusicStream(MusicDeath);
                }
                WaitTime(1); //delay to rethink your life choices
            }
        }

        //Player collision
        if(CheckCollisionCircleRec(ball_position, ball_radius, Player)){
            ball_speed.y *= -1;
            ball_speed.x = (ball_position.x - ((screen_width/2)+player_position+(player_width/2)))*8/(player_width);
        }
        
        //Hit-box overlap correction (tries 100 times correction ball position, if it doesn't work, return to last 'safe' position)
        i = 0;
        while(ball_position.x < 1 || ball_position.x > screen_width - 1 || ball_position.y < screen_height/20 || CheckCollisionCircleRec(ball_position, ball_radius, Player)){
            if(i>10){
                if(ball_position.x == grace_ball_pos.x && ball_position.y == grace_ball_pos.y){
                    menu_status = 0;
                    break;
                }else{
                    ball_position.x = grace_ball_pos.x;
                    ball_position.y = grace_ball_pos.y;
                    break;
                }
            }
            ball_position.x += ball_speed.x;
            ball_position.y -= ball_speed.y;
            i++;
        }
        grace_ball_pos = (Vector2){ball_position.x, ball_position.y};
    }
    //--------------------------------------------------------------------------------------------------

    if (menu_status == 2 || menu_status == 4){ // Stage Selection: Draw the stage options
        int leftIcon=0, rightIcon=0;

        switch(map_position){ //Save the correspondent next stage based on current map position
            case 0:
                leftIcon  = 1;
                rightIcon = 2;
                current_level = 1;
                break;
            case 1:
                leftIcon  = 3;
                rightIcon = 4;
                current_level = 2;
                break;
            case 2:
                leftIcon  = 5;
                rightIcon = 6;
                current_level = 2;
                break;
            case 3:
                leftIcon  = 7;
                rightIcon = 8;
                current_level = 3;
                break;
            case 4:
                leftIcon  = 8;
                rightIcon = 9;
                current_level = 3;
                break;
            case 5:
                leftIcon  = 8;
                rightIcon = 9;
                current_level = 3;
                break;
            case 6:
                leftIcon  = 9;
                rightIcon = 10;
                current_level = 3;
                break;
            case 7:
            case 8:
            case 9:
            case 10:
                leftIcon  = 11;
                rightIcon = 11;
                current_level = 4;
                break;
            case 11:
                current_level = 5;
                break;
        }

        //Draws line in the middle to separate paths
        DrawRectangleRec((Rectangle){(screen_width/2)-screen_width/160, screen_height/15, screen_width/160, screen_height/10}, (Color){255,0,0, 255});
        
        if(leftIcon < 11){ //Shows icon of next stage
            DrawTexturePro(Map_Icons,
            (Rectangle){0, (Map_Icons.height/4)*Map_Vector[leftIcon-1], Map_Icons.width, Map_Icons.height/4},
            (Rectangle){(screen_width/4)-screen_width/10,screen_height/15,screen_width/10,screen_width/10},
            (Vector2){0,0},
                0,
                RAYWHITE);

            DrawTexturePro(Map_Icons,
            (Rectangle){0, (Map_Icons.height/4)*Map_Vector[rightIcon-1], Map_Icons.width, Map_Icons.height/4},
            (Rectangle){(3*screen_width/4)-screen_width/10,screen_height/15,screen_width/10,screen_width/10},
            (Vector2){0,0},
                0,
                RAYWHITE);
        }else{
            DrawTexturePro(Boss_Icon,
            (Rectangle){0, Boss_Icon.height, Boss_Icon.width, Boss_Icon.height},
            (Rectangle){(screen_width/4)-screen_width/10,screen_height/15,screen_width/10,screen_width/10},
            (Vector2){0,0},
                0,
                RAYWHITE);

            DrawTexturePro(Boss_Icon,
            (Rectangle){0, Boss_Icon.height, Boss_Icon.width, Boss_Icon.height},
            (Rectangle){(3*screen_width/4)-screen_width/10,screen_height/15,screen_width/10,screen_width/10},
            (Vector2){0,0},
                0,
                RAYWHITE);
        }

        if(CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){0,0,screen_width/2,screen_height/10})){
            map_position = leftIcon;
            Next_matrix(map_position);
            menu_status = 0;
        }
        if(CheckCollisionCircleRec(ball_position, ball_radius, (Rectangle){screen_width/2,0,screen_width/2,screen_height/10})){
            map_position = rightIcon;
            Next_matrix(map_position);
            menu_status = 0;
        }
    }
    //--------------------------------------------------------------------------------------------------

    //Player actions
        
        //Check if the game should start (space)
    if(IsKeyPressed(KEY_SPACE)  || (MouseCtrl && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))){
        if(menu_status == 0){
            if(aux_bool){
                menu_status = 1;
                aux_bool    = 0;
                ball_speed  = (Vector2){(rand()%2) - 1, 6}; //Just a slightly random movement for fun purposes
            }else{
                aux_bool    = 1;
            }
        }
        if(menu_status == 2){
            menu_status = 4;
            ball_speed  = (Vector2){(rand()%2) - 1, 6}; //Just a slightly random movement for fun purposes
        }
    }
        //Saves the game when 'S' is pressed
    if(IsKeyPressed(KEY_S)){
        Save_Game();
    }

        //Movement (position is dealt by sum with half the width of the screen)
    Vector2 mousePos = GetMousePosition();
        //move right
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) || (MouseCtrl && mousePos.x - (screen_width/2) - player_width/2 > player_position)){

        if ((screen_width/2)+player_position+player_width < screen_width-5){
            player_position =      player_position + speed       ;
        }else{
            player_position = (screen_width/2) - player_width - 5;
        }
    }
        //move left
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) || (MouseCtrl && mousePos.x - (screen_width/2) - player_width/2 < player_position)){

        if ((screen_width/2)+player_position > speed + speed){
            player_position = player_position - speed;
        }else{
            player_position =   speed - (screen_width/2) ;
        }
    }
    
    //Draw player plataform and ball
    DrawRectangleRounded(Player, 0.5, 1, RAYWHITE );

    DrawCircleV(ball_position, ball_radius, RAYWHITE);

    //--------------------------------------------------------------------------------------------------

    if (menu_status == 3){ // Dead state: Player died, get name, save score and calculate highscores
        
        ClearBackground(BLACK);
        
        Rectangle Confirm_button = {(screen_width/2)-(screen_width/5), 2*screen_height/3, screen_width/2.5, screen_height/10};
        Rectangle Text_box       = {(screen_width/2)-(screen_width/5), screen_height/2, screen_width/2.5, screen_height/10};
        DrawRectangleRec(Confirm_button, GREEN    );
        DrawRectangleRec(Text_box      , LIGHTGRAY);
        DrawText("Confirm", (screen_width/2)-(screen_width/10), 2*screen_height/3, screen_height/15, BLACK);
        DrawText(name, (screen_width/2)-(screen_width/5)+5, screen_height/2, screen_height/15, BLACK);

        //----------------------- All this part is majorly from a raylib example
        if(!MouseCtrl || (MouseCtrl && CheckCollisionPointRec(GetMousePosition(), Text_box))){
            int key = GetCharPressed();
            // Check if more characters have been pressed on the same frame
            while (key > 0)
            {
                // NOTE: Only allow keys in range [32..125]
                if ((key >= 32) && (key <= 125) && (letterCount < MAX_INPUT_CHARS))
                {
                    name[letterCount] = (char)key;
                    name[letterCount+1] = '\0'; // Add null terminator at the end of the string.
                    letterCount++;
                }

                key = GetCharPressed();         // Check next character in the queue
            }

            if (IsKeyPressed(KEY_BACKSPACE))    // Deletes one char
            {
                letterCount--;
                if (letterCount < 0) letterCount = 0;
                name[letterCount] = '\0';
            }
            }
            if (IsKeyPressed(KEY_ENTER) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, Confirm_button)))
            {
                Load_Highscores(highscores);
                if (letterCount > 0)
                {
                    Insert_Highscore(highscores, name, score);
                    Save_Highscores(highscores);
                }
                StopMusicStream(MusicDeath);
                strcpy(name, "");
                letterCount = 0;
                game_status = 0;
                Transition = 3;
                menu_status = 2;
            }
            DrawText(TextFormat("INPUT CHARS: %i/%i", letterCount, MAX_INPUT_CHARS), (screen_height/2)-(screen_width/5), screen_width/3, screen_width/40, DARKGRAY);
    }
        //------------------------
}
//--------------------------------------------------------------------------------------------------

//Draw the Leaderboard menu and it's functions
void Draw_Leaderboards(){
    char aux[10];
    ClearBackground(BLACK);

    //Sets exit button
    Rectangle Exit_button = {20, screen_height-(screen_height/10) - 5, (int)screen_width/4.4, (int)5+screen_width/30};
    DrawRectangleRec(Exit_button, RED);

    //Exit button function
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        Vector2 mousePos = GetMousePosition(); //Get and save mouse position
        //Save, then back to main menu with transition
        if(CheckCollisionPointRec(mousePos, Exit_button)){
            game_status = 0;
            menu_status = 2;
            Transition  = 0;
        }
    }

    Load_Highscores(highscores);
    //Draw name texts and Exit button text
    const int x_offset_leaderboards = 25;
    DrawTexturePro(Leaderboard_Icons,
         (Rectangle){0, (Leaderboard_Icons.height/5)*0, Leaderboard_Icons.width, Leaderboard_Icons.height/5},
          (Rectangle){x_offset_leaderboards/2,screen_width/32,screen_width/15,screen_width/15},
           (Vector2){0,0},
            0,
             RAYWHITE);
    DrawText(highscores[0].nome, x_offset_leaderboards+screen_width/15, 00                    + (screen_height/10)              , (int)screen_width/30, RAYWHITE);
    DrawTexturePro(Leaderboard_Icons,
         (Rectangle){0, (Leaderboard_Icons.height/5), Leaderboard_Icons.width, Leaderboard_Icons.height/5},
          (Rectangle){x_offset_leaderboards/2,screen_width/10+x_offset_leaderboards/2,screen_width/15,screen_width/15},
           (Vector2){0,0},
            0,
             RAYWHITE);
    DrawText(highscores[1].nome, x_offset_leaderboards+screen_width/15, (screen_height/32)    + (screen_height/10) * 2          , (int)screen_width/30, RAYWHITE);
    DrawTexturePro(Leaderboard_Icons,
         (Rectangle){0, (Leaderboard_Icons.height/5)*2, Leaderboard_Icons.width, Leaderboard_Icons.height/5},
          (Rectangle){x_offset_leaderboards/2,1.8*screen_width/10,screen_width/15,screen_width/15},
           (Vector2){0,0},
            0,
             RAYWHITE);
    DrawText(highscores[2].nome, x_offset_leaderboards+screen_width/15, (screen_height/32)*2  + (screen_height/10) * 3          , (int)screen_width/30, RAYWHITE);
    DrawTexturePro(Leaderboard_Icons,
         (Rectangle){0, (Leaderboard_Icons.height/5)*3, Leaderboard_Icons.width, Leaderboard_Icons.height/5},
          (Rectangle){x_offset_leaderboards/2,2.5*screen_width/10+x_offset_leaderboards/2,screen_width/15,screen_width/15},
           (Vector2){0,0},
            0,
             RAYWHITE);
    DrawText(highscores[3].nome, x_offset_leaderboards+screen_width/15, (screen_height/32)*3  + (screen_height/10) * 4          , (int)screen_width/30, RAYWHITE);
    DrawTexturePro(Leaderboard_Icons,
         (Rectangle){0, (Leaderboard_Icons.height/5)*4, Leaderboard_Icons.width, Leaderboard_Icons.height/5},
          (Rectangle){x_offset_leaderboards/2,3.3*screen_width/10,screen_width/15,screen_width/15},
           (Vector2){0,0},
            0,
             RAYWHITE);
    DrawText(highscores[4].nome, x_offset_leaderboards+screen_width/15, (screen_height/32)*4  + (screen_height/10) * 5          , (int)screen_width/30, RAYWHITE);

    const int x_offset_scores = screen_width/2;
    snprintf(aux, sizeof(aux), "%d", highscores[0].score);
    DrawText(aux, x_offset_scores, 00                    + (screen_height/10)              , (int)screen_width/30, RAYWHITE);
    snprintf(aux, sizeof(aux), "%d", highscores[1].score);
    DrawText(aux, x_offset_scores, (screen_height/32)    + (screen_height/10) * 2          , (int)screen_width/30, RAYWHITE);
    snprintf(aux, sizeof(aux), "%d", highscores[2].score);
    DrawText(aux, x_offset_scores, (screen_height/32)*2  + (screen_height/10) * 3          , (int)screen_width/30, RAYWHITE);
    snprintf(aux, sizeof(aux), "%d", highscores[3].score);
    DrawText(aux, x_offset_scores, (screen_height/32)*3  + (screen_height/10) * 4          , (int)screen_width/30, RAYWHITE);
    snprintf(aux, sizeof(aux), "%d", highscores[4].score);
    DrawText(aux, x_offset_scores, (screen_height/32)*4  + (screen_height/10) * 5          , (int)screen_width/30, RAYWHITE);
    DrawText("Exit"                    , x_offset_leaderboards,  screen_height        - (screen_height/10)              , (int)screen_width/32, RAYWHITE);

}
//--------------------------------------------------------------------------------------------------

//Load the highscores from 'highscores.bin'.
//The file holds HIGHSCORE_COUNT raw TIPO_SCORE records written with fwrite(), so it is read
//back in binary mode with fread(). Missing or truncated files leave the remaining slots empty.
void Load_Highscores(TIPO_SCORE arr[]){
    memset(arr, 0, sizeof(TIPO_SCORE) * HIGHSCORE_COUNT);
    FILE *file = fopen(HIGHSCORES_FILE, "rb");
    if (!file) return;
    size_t count = fread(arr, sizeof(TIPO_SCORE), HIGHSCORE_COUNT, file);
    fclose(file);
    for (size_t i = 0; i < HIGHSCORE_COUNT; i++)
    {
        if (i >= count) memset(&arr[i], 0, sizeof(TIPO_SCORE));
        arr[i].nome[sizeof(arr[i].nome) - 1] = '\0'; // never trust the file to be NUL-terminated
    }
}

//Insert a score into the (descending) table; scores that do not make the top HIGHSCORE_COUNT are dropped.
//Ties rank above older entries, as in the original game.
void Insert_Highscore(TIPO_SCORE arr[], const char *name, int score){
    int pos = HIGHSCORE_COUNT;
    while (pos > 0 && score >= arr[pos - 1].score) pos--;
    if (pos >= HIGHSCORE_COUNT) return;
    memmove(&arr[pos + 1], &arr[pos], sizeof(TIPO_SCORE) * (HIGHSCORE_COUNT - 1 - pos));
    snprintf(arr[pos].nome, sizeof(arr[pos].nome), "%s", name);
    arr[pos].score = score;
}

//Save the highscores to 'highscores.bin' in binary mode.
void Save_Highscores(const TIPO_SCORE arr[]){
    FILE *file = fopen(HIGHSCORES_FILE, "wb");
    if (!file) return;
    if (fwrite(arr, sizeof(TIPO_SCORE), HIGHSCORE_COUNT, file) != HIGHSCORE_COUNT)
        TraceLog(LOG_WARNING, "Could not write %s", HIGHSCORES_FILE);
    fclose(file);
}
//--------------------------------------------------------------------------------------------------

//Load next frame of transition
void change_screen(){
    const int AnimationTotalFrames = 31; //Texture size in frames
    timer += GetFrameTime()            ;
    if(timer > 0.067){                   // best animation speed
        timer = 0.0                    ;
        current_frame++                ;
    }
    //Draw the part (current frame) of the spritesheet 
    DrawTexturePro(ChangeScreenAnimation, (Rectangle){0, (ChangeScreenAnimation.height/AnimationTotalFrames)*current_frame, ChangeScreenAnimation.width, ChangeScreenAnimation.height/AnimationTotalFrames}, (Rectangle){0,0,screen_width,screen_height}, (Vector2){0,0}, 0, RAYWHITE); 
}
//--------------------------------------------------------------------------------------------------

//Load current save
    /*Save txt order: 
     { 1° - Game blocks matrix }
     { 2° - Map Vector         }
     { 3° - Player Status: health, level, position, score}
    */
void Load_Game(){
    FILE *save;
    int i, j;
    char CCaux, saveAux;
    if (access("Current_save.txt", F_OK) != 0) {
        New_Game();
    }else{
        save = fopen("Current_save.txt", "r");
        if(save){
            for(j=0;j<MAX_LINES;j++){
                for(i=0;i<MAX_COLUMN;i++){
                    saveAux = fgetc(save);
                    switch(saveAux){
                        case '-':
                            Current_Game_Matrix[j][i] = 0;
                            break;
                        case 'R':
                            Current_Game_Matrix[j][i] = 1;
                            break;
                        case 'G':
                            Current_Game_Matrix[j][i] = 2;
                            break;
                        case 'B':
                            Current_Game_Matrix[j][i] = 3;
                            break;
                        case 'Y':
                            Current_Game_Matrix[j][i] = 4;
                            break;
                        case 'X':
                            Current_Game_Matrix[j][i] = 5;
                            break;
                    }
                }
                CCaux = fgetc(save)                      ;  
            }
            CCaux = fgetc(save)                          ;
            for(i=0;i<10;i++){
                Map_Vector[i] = fgetc(save) - '0';
            }
            health           = fgetc(save) - '0'                   ;
            CCaux            = fgetc(save)                         ; 
            current_level    = fgetc(save) - '0'                   ;
            CCaux            = fgetc(save)                         ; 
            map_position     = fgetc(save) - '0'                   ;
            CCaux            = fgetc(save)                         ; 
            score            = fgetc(save)                         ;
            score *= 20;
            
            fclose(save);
        }
    }
}
//--------------------------------------------------------------------------------------------------

//Save current game
    /*Save txt order: 
     { 1° - Game blocks matrix }
     { 2° - Map Vector         }
     { 3° - Player Status: health, level, position, score}
    */
void Save_Game(){
    FILE *save;
    int i, j;
    char CCaux, saveAux, currentChar;
        save = fopen("Current_save.txt", "w");
        if(save){
            for(j=0;j<MAX_LINES;j++){
                for(i=0;i<MAX_COLUMN;i++){
                    switch(Current_Game_Matrix[j][i]){
                        case 0:
                            currentChar = '-';
                            break;
                        case 1:
                            currentChar = 'R';
                            break;
                        case 2:
                            currentChar = 'G';
                            break;
                        case 3:
                            currentChar = 'B';
                            break;
                        case 4:
                            currentChar = 'Y';
                            break;
                        case 5:
                            currentChar = 'X';
                            break;
                    }
                    fputc(currentChar, save) ;
                }
                fputc('\n', save)            ;
            }
            fputc('\n', save)                ;
        for(i=0;i<10;i++){
                fputc(Map_Vector[i]+'0', save);
            }
        fputc(health+'0' ,save)        ;
        fputc(' ', save)               ;
        fputc(current_level+'0' ,save) ;
        fputc(' ', save)               ;
        fputc(map_position+'0' ,save)  ;
        fputc(' ', save)               ;
        fputc(score/20 ,save)           ;
        fclose(save);
        }
}
//--------------------------------------------------------------------------------------------------

//Current save structure
    /*Save txt order: 
     { 1° - Game blocks matrix }
     { 2° - Map Vector         }
     { 3° - Player Status: health, level, position, score}
    */
void New_Game(){
    FILE *save;
    int i, j, randAux;
    char currentChar = '-';
    save = fopen("Current_save.txt", "w");
    if(save){
        for(j=0;j<MAX_LINES;j++){
                for(i=0;i<MAX_COLUMN;i++){
                    randAux = rand()%6       ;
                    switch(randAux){
                        case 0:
                        case 1:
                            currentChar = 'R';
                            break;
                        case 2:
                            currentChar = 'G';
                            break;
                        case 3:
                            currentChar = 'B';
                            break;
                        case 4:
                            currentChar = 'Y';
                            break;
                        case 5:
                            currentChar = 'X';
                            break;
                    }
                    fputc(currentChar, save) ;
                }
                fputc('\n', save)            ;
            }
            fputc('\n', save)                ;
        for(i=0;i<10;i++){
                fputc((rand()%4) + '0', save);
            }
        fputc(3+'0',save);
        fputc(' ',save)  ;
        fputc('0',save)  ;
        fputc(' ',save)  ;
        fputc('0',save)  ;
        fputc(' ',save)  ;
        fputc( 0 ,save)  ;
        fclose   (save)  ;
        Load_Game(    )  ;
    }
}
//--------------------------------------------------------------------------------------------------

//Creates a new matrix of game, for 'next stage' purposes
void Next_matrix(int map_position){
    FILE * fase;
    game_time           = 0;
    game_speed          = 0;
    int i, j;
    char faseAux = '-', CCaux;
    switch (map_position)
    { // Save the correspondent next stage based on current map position
    case 1:
    case 2:
        fase = fopen("resources/Stages/nivel1.txt", "r");
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        fase = fopen("resources/Stages/nivel2.txt", "r");
        break;
    case 7:
    case 8:
    case 9:
    case 10:
        fase = fopen("resources/Stages/nivel3.txt", "r");
        break;
    case 11:
        fase = fopen("resources/Stages/nivel4.txt", "r");
        break;
    }
    if (fase)
    {
        for (j = 0; j < MAX_LINES; j++)
        {
            for (i = 0; i < MAX_COLUMN; i++)
            {
                faseAux = fgetc(fase);
                switch (faseAux)
                {
                case '-':
                    Current_Game_Matrix[j][i] = 0;
                    break;
                case 'R':
                    Current_Game_Matrix[j][i] = 1;
                    break;
                case 'G':
                    Current_Game_Matrix[j][i] = 2;
                    break;
                case 'B':
                    Current_Game_Matrix[j][i] = 3;
                    break;
                case 'Y':
                    Current_Game_Matrix[j][i] = 4;
                    break;
                case 'X':
                    Current_Game_Matrix[j][i] = 5;
                    break;
                }
            }
            CCaux = fgetc(fase);
        }
    }
}
//--------------------------------------------------------------------------------------------------

//Check button or rectangle collision with ball and mouse (if mouse controls enabled)
int Check_Button   (Rectangle current_button){
    const int ball_radius   = screen_height / 54;
    Vector2   mouse_pos     = GetMousePosition();

    if(CheckCollisionCircleRec(ball_position, ball_radius, current_button) || (CheckCollisionPointRec(mouse_pos, current_button) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && MouseCtrl)){
        return 1;
    }else{
        return 0;
    }
}
//--------------------------------------------------------------------------------------------------

// Verify and execute special block effects depending on map
    /*Special effects per map code:
        Battle  icon (0) - Red blocks make the game faster
        Chest   icon (1) - Green blocks give extra score
        Mystery icon (2) - Teleports ball when hitting purple blocks
        Star    icon (3) - Yellow blocks centralize the player (teleports to center)
        Boss    icon     - All previous effects
    */
   /*                   case '-':
                            Current_Game_Matrix[j][i] = 0;
                            break;
                        case 'R':
                            Current_Game_Matrix[j][i] = 1;
                            break;
                        case 'G':
                            Current_Game_Matrix[j][i] = 2;
                            break;
                        case 'B':
                            Current_Game_Matrix[j][i] = 3;
                            break;
                        case 'Y':
                            Current_Game_Matrix[j][i] = 4;
                            break;
                        case 'X':
                            Current_Game_Matrix[j][i] = 5;*/
void Block_Effects (int block_code){
    if(map_position != 0){
        int current_map_code;
        if(map_position != 11){
            current_map_code = Map_Vector[map_position-1];  //Saves what icon is the current map
        }else{
            current_map_code = -1;                          //Placeholder to use all effects if fighting the boss
        }

        if(current_map_code == 0 || current_map_code == -1){//If is battle icon or boss AND the block is red, speeds up the game
            if(block_code == 1){
                ball_speed.x *= (rand()%4)-2;
                ball_speed.y *= (rand()%4)-2;
                if(ball_speed.x == 0 || ball_speed.y == 0){
                    ball_speed.x += 1;
                    ball_speed.y += 1;
                }
            }
        }

        if(current_map_code == 1 || current_map_code == -1){//If is chest icon or boss AND the block is green, adds score
            if(block_code == 2){
                score += 25;
            }
        }

        if(current_map_code == 2 || current_map_code == -1){//If is mystery icon or boss AND the block is purple, teleports ball
            if(block_code == 5){
                ball_position.x = screen_width/((rand()%5)+1);
                ball_position.y = screen_height/2;
            }
        }

        if(current_map_code == 3 || current_map_code == -1){//If is star icon or boss AND the block is yellow, teleports player
            if(block_code == 4){
                player_position = 0;
            }
        }
    }
}        
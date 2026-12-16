#pragma once
#include "GameEngine_Ver3_83.h"
#include <fstream>
#include <sstream>

//ゲーム内全域で使用する構造体などを定義する
//-----------------------------------------------------------------------------------------------

#include "fpscounter.h"

#include "task_Effect00.h"

//-----------------------------------------------------------------------------------------------
namespace MyPG
{
    //<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<
    //----------------------------------------------
    //カメラ基本形
    class Camera
    {
        Camera() {}
        Camera(
            const ML::Vec3& tg_,
            const ML::Vec3& pos_,
            const ML::Vec3& up_,
            float fov_,
            float np_,
            float fp_,
            float asp_);

    public:
        //ビュー情報（方向関連）
        ML::Vec3 target;     //被写体の位置
        ML::Vec3 pos;        //カメラの位置
        ML::Vec3 up;         //カメラの上方向を示すベクトル

        //射影情報（視野範囲関連）
        float fov;          //視野角
        float nearPlane;    //前クリップ平面
        float forePlane;    //後クリップ平面
        float aspect;       //画面の比率

        //行列情報
        ML::Mat4x4 matView, matProj;

        ~Camera();

        using SP = shared_ptr<Camera>;

        //カメラを生成する
        static SP Create(
            const ML::Vec3& tg_,
            const ML::Vec3& pos_,
            const ML::Vec3& up_,
            float fov_,
            float np_,
            float fp_,
            float asp_);

        //カメラの設定
        void UpDate();
    };

    //----------------------------------------------
    class MyGameEngine : public GameEngine
    {
    public:
        MyGameEngine();

        //ゲームエンジンに追加したものの初期化と開放
        bool Initialize(HWND wnd_);
        ~MyGameEngine();

        //ゲームエンジンに追加したもののステップ処理
        void UpDate();

        //3DPG1対応により追加
        //2D描画環境のデフォルトパラメータ設定
        void Set2DRenderState(DWORD l_);

        //3D描画環境のデフォルトパラメータ設定
        void Set3DRenderState(DWORD l_);

        //ゲームエンジンに追加したいものは下に加える
        //----------------------------------------------
        MyPG::Camera::SP camera[4];

        XI::Mouse::SP mouse;
        XI::GamePad::SP in1, in2, in3, in4;

        //２Ｄカメラ矩形
        ML::Box2D camera2D;
        map<string, float> evFlags;

        bool GameOverFlag = false; //ゲームオーバーフラグ
        bool GameClearFlag = false; //クリアフラグ
        bool unHitEnemy = false; //敵との当たり判定

        int GameOverCnt;
        int MaxGameOver;

        bool Jump2Check; //ジャンプ2判定
        bool DestroyFlag; //破壊フラグ
        bool AttackFlag; //攻撃フラグ

        bool TransparentFlag; //透明フラグ

        //----------------------------------------------
        FPSCounter* c;

        int stage;

        //エフェクト生成
        Effect00::Object::SP CreateEffect(int no, ML::Vec2 pos);

        void Dbg_ToConsole(const char* str, ...);
        void Dbg_ToDisplay(int x, int y, const char* str, ...);
        void Dbg_ToTitle(const char* str, ...);
        void Dbg_ToBox(const char* str, ...);
        void Dbg_ToFileOut(const char* str, ...);

        //デバッグ矩形
        //ここから
        DG::Image::SP rectImage;

        enum DEBUGRECTMODE
        {
            RED, BLUE, GREEN, ORANGE,
            REDFRAME, BLUEFRAME, GREENFRAME, ORANGEFRAME,
        };

        struct DebugRectInfo
        {
            ML::Box2D r;
            int flag;
        };

        std::vector<DebugRectInfo> debugRectArray;

        //内部利用
        void debugRectLoad();
        void debugRectReset();
        void debugRectDraw();

        //表示したい矩形と表示モードを渡す
        //RED,BLUE,GREEN,ORANGEの矩形とFRAMEは枠のみ
        void debugRect(
            ML::Box2D r_,
            int flag = 4,
            int offsetx = 0,
            int offsety = 0
        );

        enum COUNTER_FLAGS
        {
            NONE,
            ACTIVE, //稼働中
            LIMIT,  //終了直後
            END,    //終了
        };

        struct COUNTER
        {
            COUNTER_FLAGS flag;
            int count;
        };

        std::map<std::string, COUNTER> counterMap;

        void InitCounter();
        void ActCounter();
        void AllEndCounter();

        COUNTER_FLAGS getCounterFlag(string str);

        void StartCounter(string str, int count);
    };
}

extern MyPG::MyGameEngine* ge;
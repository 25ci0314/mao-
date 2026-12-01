#pragma warning(disable:4996)
#pragma once

//-------------------------------------------------------------------
//ゲーム本編
//-------------------------------------------------------------------
#include "GameEngine_Ver3_83.h"

namespace Game
{
    const string defGroupName("本編");
    const string defName("統括");

    //-------------------------------------------------------------------
    //移動モード
    //-------------------------------------------------------------------
    enum class MoveMode
    {
        Foot,
        Horse,
        Doragon
    };

    //-------------------------------------------------------------------
    //リソース
    //-------------------------------------------------------------------
    class Resource : public BResource
    {
        bool Initialize() override;
        bool Finalize() override;

        Resource();

    public:
        ~Resource();

        typedef shared_ptr<Resource> SP;
        typedef weak_ptr<Resource> WP;

        static WP instance;
        static Resource::SP Create();

        DG::Image::SP img;
        DG::Image::SP imgSE;
        DG::Image::SP imgGO;
        DG::Image::SP imgTE;
        DG::Image::SP imgNO;
        DG::Image::SP imgBA;
        DG::Image::SP imgSU;
        DG::Image::SP imgNKR;
        DG::Image::SP imgBY;
    };

    //-------------------------------------------------------------------
    //ゲーム本編
    //-------------------------------------------------------------------
    class Object : public BTask
    {
    public:
        virtual ~Object();

        typedef shared_ptr<Object> SP;
        typedef weak_ptr<Object> WP;

        static Object::SP Create(bool flagGameEnginePushBack_);

        Resource::SP res;

    private:
        Object();

        bool B_Initialize();
        bool B_Finalize();

        bool Initialize();
        void UpDate() override;
        void Render2D_AF() override;
        bool Finalize();

    public:

        //デバッグ用フォント
        DG::Font::SP TestFont;

        //---------------------------------------------------------------
        //時間関係
        //---------------------------------------------------------------

        int limit;

        int time;

        //---------------------------------------------------------------
        //ゲーム終了関係
        //---------------------------------------------------------------

        bool gameEnd;

        //---------------------------------------------------------------
        //ゲームモード関係
        //---------------------------------------------------------------

        //CPU戦かどうか
        bool cpuBattle;

        //移動モード
        MoveMode moveMode;

        //タイトルからゲームモードを取得
        void Mode_Initialize();

        //徒歩モードか確認
        bool IsFootMode();

        //馬車モードか確認
        bool IsHorseMode();

        //ドラゴンモードか確認
        bool IsDoragonMode();

        //---------------------------------------------------------------
        //所持金・借金関係
        //---------------------------------------------------------------

        //魔王の所持金
        int money;

        //魔王の借金
        int debt;

<<<<<<< HEAD
        //初期借金額
        static const int INITIAL_DEBT = 10000;      //←これなんで静的変数（const + static）なん？

        //荷物を持っていない状態で被弾した際の治療費
        static const int MEDICAL_COST = 1000;

        //残りの返済額を取得
=======
        //残り返済額を取得
>>>>>>> 99b6f7f (ゲーム本編いじくりまくった（土日進捗）)
        int GetRemainingDebt();

        //借金を増やす
        void AddDebt(int amount_);

        //---------------------------------------------------------------
        //勝敗判定
        //---------------------------------------------------------------

        //勝敗を確認する
        void CheckWinner();

        //ゲーム終了処理
        void GameFinish(int winner_);

        //---------------------------------------------------------------
        //エンディングへの引き継ぎ用変数
        //---------------------------------------------------------------

        static int resultTime;

        static int resultMoney;

        static int resultDebt;

        static int resultRemainingDebt;
    };
}
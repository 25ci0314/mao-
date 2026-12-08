#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"
#include "Task_Enemy.h"

namespace AI
{
    class Object : public BTask
    {
    public:
        virtual ~Object();

        typedef shared_ptr<Object> SP;
        typedef weak_ptr<Object> WP;

        static Object::SP Create(bool flagGameEnginePushBack_);

    private:
        Object();

        bool B_Initialize();
        bool B_Finalize();

        bool Initialize();
        void UpDate() override;
        bool Finalize();

    public:

        //勇者
        Enemy::Object::SP enemy;

        //魔王の位置
        int playerX;
        int playerY;

        //追跡状態
        bool chasing;

        //-------------------------------------------------------------
        //BFS探索関係
        //-------------------------------------------------------------

        //各マスまでの距離
        int distance[15][38];

        //探索用キュー
        int queueX[570];
        int queueY[570];

        //探索開始位置
        int startX;
        int startY;

        //目標位置
        int goalX;
        int goalY;

        //次の移動先
        int nextX;
        int nextY;

        //AIカウンター
        int aiCnt;

        //-------------------------------------------------------------
        //巡回関係
        //-------------------------------------------------------------

        //各マスの訪問回数
        int visitCount[15][38];

        //巡回先
        int patrolX;
        int patrolY;

        //巡回先が決まっているか
        bool patrolTarget;

        //-------------------------------------------------------------
        //アイテム関係
        //-------------------------------------------------------------

        //アイテム自動使用タイマー
        int autoUseTimer;

        //アイテムの自動使用
        void CheckItem();

        //-------------------------------------------------------------
        //AI処理
        //-------------------------------------------------------------

        //魔王の位置を設定
        void SetPlayerPosition(int x, int y);

        //BFSで最短経路を探索
        bool SearchRoute();

        //巡回処理
        void Patrol();

        //巡回先を決定
        void SetPatrolTarget();

        //魔王を追跡
        void Chase();

        //攻撃判断
        void CheckAttack();

        //勇者の移動方向を設定
        void SetNextMove(int x, int y);

        //通行可能か判定
        bool CheckMove(int x, int y);
    };
}
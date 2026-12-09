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
        //勇者タスク
        Enemy::Object::SP enemy;

        //魔王の位置
        int playerX;
        int playerY;

        //追跡状態
        bool chasing;

        //経路探索関係
        int distance[15][38];
        bool searched[15][38];

        //最初に移動するマス
        int firstX[15][38];
        int firstY[15][38];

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

        //各マスの訪問回数
        int visitCount[15][38];

        //巡回関係
        int patrolX;
        int patrolY;
        bool patrolTarget;

        //アイテム自動使用
        int autoUseTimer;

        void CheckItem();

        //魔王の位置を設定
        void SetPlayerPosition(int x, int y);

        //経路探索
        bool SearchRoute();
        bool SearchAllRoute();

        //ワープを考慮した移動先
        bool GetNextPoint(
            int x, int y,
            int& nx, int& ny
        );

        //移動にかかるコスト
        int GetMoveCost(
            int x, int y,
            int nx, int ny
        );

        //巡回処理
        void Patrol();
        void SetPatrolTarget();

        //追跡処理
        void Chase();

        //攻撃判断
        void CheckAttack();

        //移動関係
        void SetNextMove(int x, int y);
        bool CheckMove(int x, int y);
    };
}
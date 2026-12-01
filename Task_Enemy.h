#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"
#include "BChara.h"

namespace Enemy
{
    const string defGroupName("本編");
    const string defName("勇者");

    // ==============================
    // リソース
    // ==============================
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

        // 勇者の歩行画像
        DG::Image::SP img;

        // 勇者の攻撃画像
        DG::Image::SP imgAttack;
    };

    // ==============================
    // 勇者
    // ==============================
    class Object : public BChara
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

        // ==============================
        // 操作関係
        // ==============================

        // AI操作かどうか
        bool aiControl;

        // AI操作の設定
        void SetAIControl(bool flag);

        // 2Pプレイヤーの操作
        void PlayerControl();

        // ==============================
        // 攻撃関係
        // ==============================

        // 攻撃が当たったかどうか
        bool attackHit;

        // 攻撃方向
        Direction attackDirection;

        // 勇者の攻撃開始
        void StartEnemyAttack();

        // プレイヤーへの攻撃判定
        bool CheckAttackHit(
            float playerX,
            float playerY,
            bool playerFlying
        );

        // 攻撃できるか調べる
        bool IsAttackReady();

        // 攻撃中か調べる
        bool IsAttacking();

        // 攻撃後の硬直中か調べる
        bool IsRecovering();

        // ==============================
        // 歩行アニメーション
        // ==============================

        int walkAnimCnt;
        int walkFrame;

        // ==============================
        // アイテム関係
        // ==============================

        // アイテムの取得
        void Item_Update();

        // 移動速度の更新
        void Speed_Update();
    };
}
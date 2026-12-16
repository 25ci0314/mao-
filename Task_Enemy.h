#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"
#include "BChara.h"

namespace Enemy
{
    const string defGroupName("本編");
    const string defName("勇者");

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
        DG::Image::SP imgAttack;
    };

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
        //AI操作関係
        bool aiControl;

        void SetAIControl(bool flag);
        void PlayerControl();

        //攻撃関係
        bool attackHit;
        Direction attackDirection;

        void StartEnemyAttack();

        bool CheckAttackHit(
            float playerX,
            float playerY,
            bool playerFlying
        );

        bool IsAttackReady();
        bool IsAttacking();
        bool IsRecovering();

        //攻撃の先行入力
        bool attackInput;
        Direction attackInputDirection;

        void AttackInput_Update();

        //歩行アニメーション
        int walkAnimCnt;
        int walkFrame;

        //アイテム関係
        void Item_Update();
        void Speed_Update();

        bool gameStarted;

        //オーラエフェクト関係
        Effect00::Object::SP speedEffect;
        Effect00::Object::SP powerEffect;

        void Aura_Update();
        void Aura_End();
    };
}
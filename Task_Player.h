#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"

namespace Player
{
    const string defGroupName("本編");
    const string defName("魔王");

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
        DG::Image::SP horseImg;
        DG::Image::SP dragonImg;
        DG::Image::SP deliveryGaugeImg;
    };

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
        //移動関係
        int mapX;
        int mapY;

        float posX;
        float posY;

        int targetX;
        int targetY;

        float speed;
        bool moving;

        int inputX;
        int inputY;

        int direction;
        int animFrame;
        int animCnt;

        //移動モード
        enum class MoveMode
        {
            Foot,
            Horse,
            Doragon
        };

        MoveMode moveMode;

        void Mode_Initialize();
        void UpdateSpeed();

        bool IsHorseMode();
        bool IsDoragonMode();
        bool CanMoveTo(int x, int y);

        //ワープ・沼地関係
        void Warp_Update();
        bool IsMovingOnMud();
        void ResetPackageFollow();

        //ドラゴン飛行関係
        bool flying;
        int flyTimer;
        int flyCoolTimer;

        void StartFly();
        void UpdateFly();
        void EndFly();
        bool IsFlying();

        //ドラゴン飛行エフェクト
        Effect00::Object::SP windEffect;

        void Wind_Update();
        void Wind_End();

        //1個目の荷物
        bool hasPackage;
        int packageValue;
        int packageNumber;
        int packageDeliveryX;
        int packageDeliveryY;

        float packagePosX;
        float packagePosY;

        //2個目の荷物
        bool hasPackage2;
        int packageValue2;
        int packageNumber2;
        int packageDeliveryX2;
        int packageDeliveryY2;

        float packagePosX2;
        float packagePosY2;

        //荷物の追従
        static const int FOLLOW_MAX = 24;

        float followX[FOLLOW_MAX];
        float followY[FOLLOW_MAX];

        //荷物の再取得防止
        bool dropLock;
        int dropX;
        int dropY;

        //荷物操作の先行入力
        bool packageInput;

        void PackageInput_Update();

        //荷物関係
        void PackageControl();
        void PickupPackage();
        void DropPackage();
        void DeliveryPackage();
        void DamagePackage(bool powerUp);
        void PackageFollow();

        bool IsDeliveryPoint();

        int GetPackageCount();
        int GetMaxPackage();

        bool HasPackageNumber(int number);
        bool HasDeliveryPoint(int x, int y);

        void SortPackage();
        void ClearPackage(int slot);

        //配達関係
        bool delivering;
        int deliveryTimer;
        int deliveringNumber;

        void StartDelivery();
        void UpdateDelivery();
        void CancelDelivery();
        void DeliveryGauge_Render();

        //被弾関係
        int damageSpeedTimer;

        //無敵時間
        int invincibleTimer;

        bool IsInvincible();
        void TakeDamage(bool powerUp);

        //ゲームスタートフラグ（仮）
        bool gameStart;
    };
}
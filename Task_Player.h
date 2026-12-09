#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"

namespace Player
{
    const string defGroupName("–{•Ò");
    const string defName("–‚‰¤");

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
        //ˆÚ“®ŠÖŒW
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

        //ˆÚ“®ƒ‚[ƒh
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

        //ƒ[ƒvEÀ’nŠÖŒW
        void Warp_Update();
        bool IsMovingOnMud();
        void ResetPackageFollow();

        //ƒhƒ‰ƒSƒ“”òsŠÖŒW
        bool flying;
        int flyTimer;
        int flyCoolTimer;

        void StartFly();
        void UpdateFly();
        void EndFly();
        bool IsFlying();

        //1ŒÂ–Ú‚Ì‰×•¨
        bool hasPackage;
        int packageValue;
        int packageNumber;
        int packageDeliveryX;
        int packageDeliveryY;

        float packagePosX;
        float packagePosY;

        //2ŒÂ–Ú‚Ì‰×•¨
        bool hasPackage2;
        int packageValue2;
        int packageNumber2;
        int packageDeliveryX2;
        int packageDeliveryY2;

        float packagePosX2;
        float packagePosY2;

        //‰×•¨‚Ì’Ç]
        static const int FOLLOW_MAX = 24;

        float followX[FOLLOW_MAX];
        float followY[FOLLOW_MAX];

        //‰×•¨‚ÌÄæ“¾–h~
        bool dropLock;
        int dropX;
        int dropY;

        //‰×•¨‘€ì‚Ìæs“ü—Í
        bool packageInput;

        void PackageInput_Update();

        //‰×•¨ŠÖŒW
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

        //”z’BŠÖŒW
        bool delivering;
        int deliveryTimer;
        int deliveringNumber;

        void StartDelivery();
        void UpdateDelivery();
        void CancelDelivery();
        void DeliveryGauge_Render();

        //”í’eŠÖŒW
        int damageSpeedTimer;

        //–³“GŠÔ
        int invincibleTimer;

        bool IsInvincible();
        void TakeDamage(bool powerUp);
    };
}
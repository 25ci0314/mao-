#pragma warning(disable:4996)
#pragma once

//-------------------------------------------------------------------
//魔王プレイヤー
//-------------------------------------------------------------------
#include "GameEngine_Ver3_83.h"

namespace Player
{
    const string defGroupName("本編");
    const string defName("魔王");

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

        //徒歩画像
        DG::Image::SP img;

        //馬車画像
        DG::Image::SP horseImg;

        //ドラゴン画像
        DG::Image::SP dragonImg;

        //配達ゲージ画像
        DG::Image::SP deliveryGaugeImg;
    };

    //-------------------------------------------------------------------
    //魔王プレイヤー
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

        //---------------------------------------------------------------
        //移動関係
        //---------------------------------------------------------------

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

        //---------------------------------------------------------------
        //移動モード
        //---------------------------------------------------------------

        enum class MoveMode
        {
            Foot,
            Horse,
            Doragon
        };

        MoveMode moveMode;

        //モードの初期化
        void Mode_Initialize();

        //移動速度の更新
        void UpdateSpeed();

        //馬車モードか
        bool IsHorseMode();

        //ドラゴンモードか
        bool IsDoragonMode();

        //移動できるか
        bool CanMoveTo(int x, int y);

        //---------------------------------------------------------------
        //ドラゴン飛行関係
        //---------------------------------------------------------------

        //飛行中か
        bool flying;

        //飛行時間
        int flyTimer;

        //飛行クールタイム
        int flyCoolTimer;

        //飛行開始
        void StartFly();

        //飛行時間の更新
        void UpdateFly();

        //飛行終了
        void EndFly();

        //飛行中か確認
        bool IsFlying();

        //---------------------------------------------------------------
        //1個目の荷物
        //---------------------------------------------------------------

        bool hasPackage;

        int packageValue;
        int packageNumber;

        int packageDeliveryX;
        int packageDeliveryY;

        float packagePosX;
        float packagePosY;

        //---------------------------------------------------------------
        //2個目の荷物
        //---------------------------------------------------------------

        bool hasPackage2;

        int packageValue2;
        int packageNumber2;

        int packageDeliveryX2;
        int packageDeliveryY2;

        float packagePosX2;
        float packagePosY2;

        //---------------------------------------------------------------
        //荷物の追従関係
        //---------------------------------------------------------------

        static const int FOLLOW_MAX = 24;

        float followX[FOLLOW_MAX];
        float followY[FOLLOW_MAX];

        //---------------------------------------------------------------
        //荷物の再取得防止
        //---------------------------------------------------------------

        bool dropLock;

        int dropX;
        int dropY;

        //---------------------------------------------------------------
        //荷物関係の処理
        //---------------------------------------------------------------

        //荷物の操作
        void PackageControl();

        //荷物取得
        void PickupPackage();

        //荷物を置く
        void DropPackage();

        //荷物の配達
        void DeliveryPackage();

        //荷物へのダメージ
        void DamagePackage(bool powerUp);

        //荷物の追従
        void PackageFollow();

        //配達先か確認
        bool IsDeliveryPoint();

        //現在持っている荷物の数
        int GetPackageCount();

        //持つことができる荷物の最大数
        int GetMaxPackage();

        //指定した番号の荷物を持っているか
        bool HasPackageNumber(int number);

        //指定した配達先の荷物を持っているか
        bool HasDeliveryPoint(int x, int y);

        //荷物を整理する
        void SortPackage();

        //荷物の情報を消す
        void ClearPackage(int slot);

        //---------------------------------------------------------------
        //配達時間関係
        //---------------------------------------------------------------

        //配達中か
        bool delivering;

        //配達経過時間
        int deliveryTimer;

        //配達中の荷物番号
        int deliveringNumber;

        //配達開始
        void StartDelivery();

        //配達時間の更新
        void UpdateDelivery();

        //配達キャンセル
        void CancelDelivery();

        //配達ゲージ描画
        void DeliveryGauge_Render();

        //---------------------------------------------------------------
        //被弾関係
        //---------------------------------------------------------------

        //被弾後の速度上昇時間
        int damageSpeedTimer;

        //魔王がダメージを受ける
        void TakeDamage(bool powerUp);
    };
}
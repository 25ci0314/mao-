#pragma warning(disable:4996)
#pragma once

#include "GameEngine_Ver3_83.h"

namespace Board
{
    const string defGroupName("本編");
    const string defName("マップ");

    //------------------------------------------------------------------
    // リソース
    //------------------------------------------------------------------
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

        // 背景画像
        DG::Image::SP backImg;

        // 壁の画像
        DG::Image::SP img;

        // 家の画像
        DG::Image::SP houseDown;
        DG::Image::SP houseUp;
        DG::Image::SP houseLeft;
        DG::Image::SP houseRight;

        // 配達先の画像
        DG::Image::SP moveImg;

        // 床・沼地の画像
        DG::Image::SP floorImg;
    };

    //------------------------------------------------------------------
    // マップ
    //------------------------------------------------------------------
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

        // マップの左上位置
        int boardX;
        int boardY;

        // 1マスの大きさ
        int cellSize;

        // マップの横と縦のマス数
        static const int MAP_W = 38;
        static const int MAP_H = 15;

        // マップデータ
        int map[MAP_H][MAP_W];

        // 現在のマップ番号
        int mapNumber;

        // 上下の家の位置
        int houseX[5];

        // マップの初期化
        void Board_Initialize();

        // マップ共通部分の作成
        void BaseMap_Initialize();

        // マップ1の作成
        void Map1_Initialize();

        // マップ2の作成
        void Map2_Initialize();

        // マップ3の作成
        void Map3_Initialize();

        // 壁の判定
        bool IsWall(int x, int y);

        // 家の判定
        bool IsHouse(int x, int y);

        // 沼地の判定
        bool IsMud(int x, int y);

        // ワープ通路の判定
        bool IsWarp(int x, int y);

        // ワープ先の取得
        bool GetWarpPoint(int x, int y, int& wx, int& wy);

        // 背景の描画
        void Back_Render();

        // 床の描画
        void Floor_Render();

        //--------------------------------------------------------------
        // 配達先関係
        //--------------------------------------------------------------

        static const int MAX_DELIVERY = 14;

        int deliveryX[MAX_DELIVERY];
        int deliveryY[MAX_DELIVERY];

        // 配達先の初期化
        void Delivery_Initialize();

        // 配達先か確認
        bool IsDeliveryPoint(int x, int y);

        //--------------------------------------------------------------
        // 配達先のマーカー
        //--------------------------------------------------------------

        // マーカーのアニメーション用
        int moveCnt;

        // 配達先の描画
        void Delivery_Render();

        // 青いマーカーの描画
        void DeliverySquare_Render(int x, int y);
    };
}
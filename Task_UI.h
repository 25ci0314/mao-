#pragma warning(disable:4996)
#pragma once

#include "BChara.h"
#include "Task_StartTimer.h"

namespace UI
{
    const string defGroupName("UI");
    const string defName("NoName");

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

        //フォント画像
        DG::Image::SP font;

        //配達先の吹き出し画像
        DG::Image::SP deliveryImg;

        //残り返済額の画像
        DG::Image::SP debtImg;
    };

    //-------------------------------------------------------------------
    //UI
    //-------------------------------------------------------------------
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


        //---------------------------------------------------------------
        //残り時間UI
        //---------------------------------------------------------------

        //タイマー位置調整
        //---------------------------------------------------------------
        //残り時間
        //---------------------------------------------------------------

        ML::Vec2 tPos;

        const int size = 4;

        int time;

        //文字変換
        BChara::DrawInfo font_ward(int ward_);

        //数字変換
        BChara::DrawInfo font_number(int num_);

        //描画数字計算
        void Number_Process(int nx_, int ny_, int n_);

        //残り時間描画
        void Timer_Render(int px_, int py_, int time_);

        //---------------------------------------------------------------
        //持っている荷物価値UI
        //---------------------------------------------------------------
        
        //描画位置調整
        ML::Vec2 ppPos;

        //荷物価値受け取り変数
        void PackagePrice_Render(int ppx_, int ppy_);

        //---------------------------------------------------------------
        //所持金・借金UI
        //所持金・残り返済額
        //---------------------------------------------------------------

        //所持金の表示位置
        ML::Vec2 moneyPos;

        //残り返済額の表示位置
        ML::Vec2 debtPos;

        //所持金と残り返済額の描画
        void Money_Render();

        //数字の描画
        void Number_Render(int px_, int py_, int number_);

        //---------------------------------------------------------------
        //配達先
        //---------------------------------------------------------------

        //すべての配達先を描画
        void Delivery_Render();

        //指定した家に吹き出しを描画
        void DeliveryIcon_Render(int x_, int y_, int number_);

        //---------------------------------------------------------------
        //勇者のアイテム欄
        //---------------------------------------------------------------

        //アイテム欄の描画
        void Item_Render();
    };
}
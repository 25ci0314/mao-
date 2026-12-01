#pragma warning(disable:4996)
#pragma once

#include "BChara.h"
#include "Task_StartTimer.h"

namespace UI
{
    const string defGroupName("UI");
    const string defName("NoName");

    //-------------------------------------------------------------------
    //ƒŠƒ\[ƒX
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

        //ƒtƒHƒ“ƒg‰æ‘œ
        DG::Image::SP font;

        //”z’Bæ‚Ì‚«o‚µ‰æ‘œ
        DG::Image::SP deliveryImg;

        //c‚è•ÔÏŠz‚Ì‰æ‘œ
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

<<<<<<< HEAD

        //---------------------------------------------------------------
        //c‚èŠÔUI
        //---------------------------------------------------------------

        //ƒ^ƒCƒ}[ˆÊ’u’²®
=======
        //---------------------------------------------------------------
        //c‚èŠÔ
        //---------------------------------------------------------------

>>>>>>> 99b6f7f (ã‚²ãƒ¼ãƒ æœ¬ç·¨ã„ã˜ãã‚Šã¾ãã£ãŸï¼ˆåœŸæ—¥é€²æ—ï¼‰)
        ML::Vec2 tPos;

        const int size = 4;

        int time;

        //•¶š•ÏŠ·
        BChara::DrawInfo font_ward(int ward_);

        //”š•ÏŠ·
        BChara::DrawInfo font_number(int num_);

        //c‚èŠÔ•`‰æ
        void Timer_Render(int px_, int py_, int time_);

        //---------------------------------------------------------------
<<<<<<< HEAD
        //‚Á‚Ä‚¢‚é‰×•¨‰¿’lUI
        //---------------------------------------------------------------
        
        //•`‰æˆÊ’u’²®
        ML::Vec2 ppPos;

        //‰×•¨‰¿’ló‚¯æ‚è•Ï”
        int pPrice;

        void PackagePrice_Render(int ppx_, int ppy_, int pp_);

        //---------------------------------------------------------------
        //Š‹àEØ‹àUI
=======
        //Š‹àEc‚è•ÔÏŠz
>>>>>>> 99b6f7f (ã‚²ãƒ¼ãƒ æœ¬ç·¨ã„ã˜ãã‚Šã¾ãã£ãŸï¼ˆåœŸæ—¥é€²æ—ï¼‰)
        //---------------------------------------------------------------

        //Š‹à‚Ì•\¦ˆÊ’u
        ML::Vec2 moneyPos;

        //c‚è•ÔÏŠz‚Ì•\¦ˆÊ’u
        ML::Vec2 debtPos;

        //Š‹à‚Æc‚è•ÔÏŠz‚Ì•`‰æ
        void Money_Render();

        //”š‚Ì•`‰æ
        void Number_Render(int px_, int py_, int number_);

        //---------------------------------------------------------------
        //”z’Bæ
        //---------------------------------------------------------------

        //‚·‚×‚Ä‚Ì”z’Bæ‚ğ•`‰æ
        void Delivery_Render();

        //w’è‚µ‚½‰Æ‚É‚«o‚µ‚ğ•`‰æ
        void DeliveryIcon_Render(int x_, int y_, int number_);

        //---------------------------------------------------------------
        //—EÒ‚ÌƒAƒCƒeƒ€—“
        //---------------------------------------------------------------

        //ƒAƒCƒeƒ€—“‚Ì•`‰æ
        void Item_Render();
    };
}
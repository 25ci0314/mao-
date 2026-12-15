//-------------------------------------------------------------------
//
//-------------------------------------------------------------------
#include "MyPG.h"
#include "Task_UI.h"
#include "Task_Game.h"
#include "Task_Board.h"
#include "Task_Item.h"
#include "Task_Player.h"
#include "Task_Enemy.h"
#include "Task_StartTimer.h"

namespace UI
{
    Resource::WP Resource::instance;

    //-------------------------------------------------------------------
    //リソースの初期化
    //-------------------------------------------------------------------
    bool Resource::Initialize()
    {
        //フォント画像の読み込み
        this->font =
            DG::Image::Create("./data/image/pixel_font.png");

        //配達先の吹き出し画像の読み込み
        this->deliveryImg =
            DG::Image::Create("./data/image/Package_UI.png");

        //残り返済額の画像の読み込み
        this->debtImg =
            DG::Image::Create("./data/image/残り返済額.png");

        //ゲージ画像読み込み
        this->gauge = DG::Image::Create("./data/image/bar.png");

        return true;
    }

    //-------------------------------------------------------------------
    //リソースの解放
    //-------------------------------------------------------------------
    bool Resource::Finalize()
    {
        //フォント画像の解放
        this->font.reset();

        //配達先の吹き出し画像の解放
        this->deliveryImg.reset();

        //残り返済額の画像の解放
        this->debtImg.reset();

        return true;
    }

    //-------------------------------------------------------------------
    //「初期化」タスク生成時に１回だけ行う処理
    //-------------------------------------------------------------------
    bool Object::Initialize()
    {
        //スーパークラス初期化
        __super::Initialize(defGroupName, defName, true);

        //リソースクラス生成orリソース共有
        this->res = Resource::Create();

        //★データ初期化

        //残り時間の初期化
        this->time = 0;

        //残り時間の表示位置
        this->tPos = ML::Vec2(1100, 50);

        //所持金の表示位置
        this->moneyPos = ML::Vec2(50, 50);

        //残り返済額の表示位置
        this->debtPos = ML::Vec2(600, 50);

        //描画優先度
        //家や壁より手前に描画するための設定
        this->render2D_Priority[1] = 0.8f;

        //★タスクの生成

        return true;
    }

    //-------------------------------------------------------------------
    //「終了」タスク消滅時に１回だけ行う処理
    //-------------------------------------------------------------------
    bool Object::Finalize()
    {
        //★データ＆タスク解放

        if (!ge->QuitFlag() && this->nextTaskCreate)
        {
            //★引き継ぎタスクの生成
        }

        return true;
    }

    //-------------------------------------------------------------------
    //「更新」１フレーム毎に行う処理
    //-------------------------------------------------------------------
    void Object::UpDate()
    {
    }

    //-------------------------------------------------------------------
    //「２Ｄ描画」１フレーム毎に行う処理
    //-------------------------------------------------------------------
    void Object::Render2D_AF()
    {
        //---------------------------------------------------------------
        //残り時間の描画
        //---------------------------------------------------------------
        this->Timer_Render(
            this->tPos.x,
            this->tPos.y,
            this->time
        );

        //-------------------------------------------------------------------
        //所持荷物の価値（HP）描画
        //-------------------------------------------------------------------
        this->PackagePrice_Render(ppPos.x, ppPos.y);

        //---------------------------------------------------------------
        //所持金と残り返済額の描画
        //---------------------------------------------------------------
        this->Money_Render();

        //---------------------------------------------------------------
        //配達先の吹き出しを描画
        //---------------------------------------------------------------
        this->Delivery_Render();

        //---------------------------------------------------------------
        //勇者のアイテム欄を描画
        //---------------------------------------------------------------
        this->Item_Render();
    }

    //-------------------------------------------------------------------
    //文字変換（シート未完成）
    //-------------------------------------------------------------------
    BChara::DrawInfo Object::font_ward(int ward_)
    {
        ML::Color defColor(1, 1, 1, 1);


        BChara::DrawInfo ward[] =
        {
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 0, 9 * 0, 8, 9),
                defColor
            }
        };

        return BChara::DrawInfo();
    }

    //-------------------------------------------------------------------
    //数字変換
    //-------------------------------------------------------------------
    BChara::DrawInfo Object::font_number(int num_)
    {
        ML::Color defColor(1, 1, 1, 1);

        BChara::DrawInfo number[] =
        {
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 0, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 1, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 2, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 3, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 4, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 5, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 6, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 7, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 8, 9 * 1, 8, 9),
                defColor
            },
            {
                ML::Box2D(-4 * size, -4 * size, 8 * size, 9 * size),
                ML::Box2D(8 * 9, 9 * 1, 8, 9),
                defColor
            },
        };

        //数字の範囲外防止
        if (num_ < 0 || num_ > 9)
        {
            num_ = 0;
        }

        return BChara::DrawInfo(number[num_]);
    }

    //-------------------------------------------------------------------
    //残り時間描画
    //-------------------------------------------------------------------
    void Object::Timer_Render(int px_, int py_, int time_)
    {
        //画像が存在しない場合は描画しない
        if (res == nullptr || res->font == nullptr)
        {
            return;
        }

        //数字の範囲外防止
        if (time_ < 0)
        {
            time_ = 0;
        }

        if (time_ > 999)
        {
            time_ = 999;
        }

        int h, t, w;

        //---------------------------------------------------------------
        //100の位
        //---------------------------------------------------------------
        {
            h = time_ / 100;

            BChara::DrawInfo dh = this->font_number(h);

            dh.draw.Offset(px_, py_);

            this->res->font->Draw(dh.draw, dh.src);
        }

        //---------------------------------------------------------------
        //10の位
        //---------------------------------------------------------------
        {
            t = (time_ % 100) / 10;

            BChara::DrawInfo dt = this->font_number(t);

            dt.draw.Offset(
                px_ + (this->size * 8),
                py_
            );

            this->res->font->Draw(dt.draw, dt.src);
        }

        //---------------------------------------------------------------
        //1の位
        //---------------------------------------------------------------
        {
            w = time_ % 10;

            BChara::DrawInfo dw = this->font_number(w);

            dw.draw.Offset(
                px_ + (this->size * 8 * 2),
                py_
            );

            this->res->font->Draw(dw.draw, dw.src);
        }
    }

    //-------------------------------------------------------------------
    //数字描画変換
    //-------------------------------------------------------------------
    void Object::Number_Process(int nx_, int ny_, int n_) {
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        //画像が存在しない場合は描画しない
        if (res == nullptr || res->font == nullptr)
        {
            return;
        }

        //数字の範囲外防止
        if (n_ < 0)
        {
            n_ = 0;
        }

        if (n_ > 9999)
        {
            n_ = 9999;
        }

        //バー背景
        {
            ML::Box2D draw(nx_-16, ny_-16, 96 * this->size, 32 / 4 * this->size);
            ML::Box2D src(4, 32 * 2, 96 - (4 * 2), 32);
            this->res->gauge->Draw(draw, src);
        }
        //バー本体
        {
            ML::Box2D draw(nx_-16, ny_-16, (n_ / 1500.f) * 96 * this->size, 32 / 4 * this->size);
            ML::Box2D src(4, 32, 96 - (4 * 2), 32);
            this->res->gauge->Draw(draw, src);
        }
        //---------------------------------------------------------------
        //数値化処理
        //---------------------------------------------------------------
        int h, t, w;
        //1000の位
        if (n_ >= 1000) {
            h = n_ / 1000;

            BChara::DrawInfo dh = this->font_number(h);

            dh.draw.Offset(nx_, ny_);

            this->res->font->Draw(dh.draw, dh.src);
        }

        //100の位
        if (n_ >= 100) {
            h = (n_ % 1000) / 100;

            BChara::DrawInfo dh = this->font_number(h);

            dh.draw.Offset(nx_ + (this->size * 8), ny_);

            this->res->font->Draw(dh.draw, dh.src);
        }

        //10の位
        if (n_ >= 10) {
            t = (n_ % 100) / 10;

            BChara::DrawInfo dt = this->font_number(t);

            dt.draw.Offset(nx_ + (this->size * 8 * 2), ny_);

            this->res->font->Draw(dt.draw, dt.src);
        }

        //1の位
        {
            w = n_ % 10;

            BChara::DrawInfo dw = this->font_number(w);

            dw.draw.Offset(nx_ + (this->size * 8 * 3), ny_);

            this->res->font->Draw(dw.draw, dw.src);
        }
    }

    //-------------------------------------------------------------------
    //所持荷物の価値（HP）描画
    //-------------------------------------------------------------------
    void Object::PackagePrice_Render(int ppx_, int ppy_) {
        //画像が存在しない場合は描画しない
        if (res == nullptr || res->font == nullptr)
        {
            return;
        }

        auto pl = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        if (pl->hasPackage) {
            this->Number_Process(ppx_, ppy_, pl->packageValue);
        }

        if (pl->hasPackage2) {
            this->Number_Process(ppx_, ppy_ + 32, pl->packageValue2);
        }
    }

    //-------------------------------------------------------------------
    //所持金と残り返済額を描画
    //所持金と残り返済額の描画
    //-------------------------------------------------------------------
    void Object::Money_Render()
    {
        //ゲームタスクを取得
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName,
            Game::defName
        );

        //ゲームタスクが存在しない場合
        if (game == nullptr)
        {
            return;
        }

        //リソースが存在しない場合
        if (res == nullptr)
        {
            return;
        }

        //---------------------------------------------------------------
        //所持金を取得
        //---------------------------------------------------------------
        int money = game->money;

        //---------------------------------------------------------------
        //残り返済額を取得
        //---------------------------------------------------------------
        int debt = game->GetRemainingDebt();

        //---------------------------------------------------------------
        //所持金の描画
        //---------------------------------------------------------------
        this->Number_Render(
            this->moneyPos.x,
            this->moneyPos.y,
            money
        );

        //---------------------------------------------------------------
        //残り返済額の文字画像を描画
        //---------------------------------------------------------------
        if (res->debtImg != nullptr)
        {
            ML::Box2D draw(
                this->debtPos.x - 210,
                this->debtPos.y - 25,
                190,
                60
            );

            ML::Box2D src(
                0,
                0,
                2172,
                724
            );

            this->res->debtImg->Draw(draw, src);
        }

        //---------------------------------------------------------------
        //残り返済額の数字を描画
        //---------------------------------------------------------------
        this->Number_Render(
            this->debtPos.x,
            this->debtPos.y,
            debt
        );
    }

    //-------------------------------------------------------------------
    //数字の描画
    //-------------------------------------------------------------------
    void Object::Number_Render(int px_, int py_, int number_)
    {
        //画像が存在しない場合は描画しない
        if (res == nullptr || res->font == nullptr)
        {
            return;
        }

        //マイナスの数字は表示しない
        if (number_ < 0)
        {
            number_ = 0;
        }

        //各桁の数字を保存
        int number[10];

        //桁数
        int count = 0;

        //---------------------------------------------------------------
        //1の位から順番に数字を取得
        //---------------------------------------------------------------
        do
        {
            number[count] = number_ % 10;

            number_ /= 10;

            count++;

        } while (number_ > 0 && count < 10);

        //---------------------------------------------------------------
        //大きい桁から順番に描画
        //---------------------------------------------------------------
        for (int i = count - 1; i >= 0; i--)
        {
            BChara::DrawInfo d =
                this->font_number(number[i]);

            d.draw.Offset(
                px_ + (count - 1 - i) * this->size * 8,
                py_
            );

            this->res->font->Draw(d.draw, d.src);
        }
    }

    //-------------------------------------------------------------------
    //すべての配達先を描画
    //-------------------------------------------------------------------
    void Object::Delivery_Render()
    {
        //アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        //魔王タスクを取得
        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        //---------------------------------------------------------------
        //マップ上にある荷物の配達先を描画
        //---------------------------------------------------------------
        if (item != nullptr)
        {
            //すべてのアイテムを調べる
            for (int i = 0; i < Item::Object::MAX_ITEMS; i++)
            {
                //存在している荷物か確認
                if (item->items[i].active &&
                    item->items[i].type == Item::Item_Package)
                {
                    //荷物の配達先を取得
                    int x = item->items[i].deliveryX;
                    int y = item->items[i].deliveryY;

                    //荷物の番号を取得
                    int number = item->items[i].number;

                    //配達先の吹き出しを描画
                    this->DeliveryIcon_Render(
                        x,
                        y,
                        number
                    );
                }
            }
        }

        //---------------------------------------------------------------
        //魔王が持っている荷物の配達先を描画
        //---------------------------------------------------------------
        if (player != nullptr)
        {
            //-----------------------------------------------------------
            //1個目の荷物
            //-----------------------------------------------------------
            if (player->hasPackage)
            {
                //荷物を拾っても吹き出しを消さない
                this->DeliveryIcon_Render(
                    player->packageDeliveryX,
                    player->packageDeliveryY,
                    player->packageNumber
                );
            }

            //-----------------------------------------------------------
            //2個目の荷物
            //-----------------------------------------------------------
            if (player->hasPackage2)
            {
                //馬車が持っている2個目の荷物の配達先
                this->DeliveryIcon_Render(
                    player->packageDeliveryX2,
                    player->packageDeliveryY2,
                    player->packageNumber2
                );
            }
        }
    }

    //-------------------------------------------------------------------
    //指定した家に吹き出しを描画
    //-------------------------------------------------------------------
    void Object::DeliveryIcon_Render(
        int x_,
        int y_,
        int number_)
    {
        //---------------------------------------------------------------
        //マップタスクを取得
        //---------------------------------------------------------------
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        //マップが存在しない場合
        if (board == nullptr)
        {
            return;
        }

        //画像が存在しない場合
        if (res == nullptr || res->deliveryImg == nullptr)
        {
            return;
        }

        //荷物の番号が範囲外の場合
        if (number_ < 1 || number_ > 5)
        {
            return;
        }

        //正しい配達先か確認
        if (!board->IsDeliveryPoint(x_, y_))
        {
            return;
        }

        //---------------------------------------------------------------
        //吹き出し画像の切り取り範囲
        //左から1番、2番、3番、4番、5番
        //隣の吹き出しが映り込まないように調整
        //---------------------------------------------------------------
        ML::Box2D deliverySrc[5] =
        {
            ML::Box2D(16,   140, 412, 425), //1番
            ML::Box2D(445,  140, 410, 425), //2番
            ML::Box2D(865,  140, 418, 425), //3番
            ML::Box2D(1285, 140, 422, 425), //4番
            ML::Box2D(1710, 140, 426, 425)  //5番
        };

        //---------------------------------------------------------------
        //マス座標を画面座標に変換
        //---------------------------------------------------------------
        int px = board->boardX +
            x_ * board->cellSize;

        int py = board->boardY +
            y_ * board->cellSize;

        //---------------------------------------------------------------
        //家の位置に合わせて吹き出しの位置を調整
        //壁に重ならないように入口側へ表示する
        //---------------------------------------------------------------

        //上側の家
        if (y_ == 3)
        {
            py -= 64;
        }

        //下側の家
        else if (y_ == 11)
        {
            px += 36;
            py += 48;
        }

        //左側の家
        else if (x_ == 3)
        {
            px -= 24;
            py -= 12;
        }

        //右側の家
        else if (x_ == 34)
        {
            px += 80;
        }

        //---------------------------------------------------------------
        //吹き出しの描画サイズ
        //---------------------------------------------------------------
        int iconW = 48;
        int iconH = 48;

        //---------------------------------------------------------------
        //吹き出しの描画位置
        //---------------------------------------------------------------
        ML::Box2D draw(
            px - 8,
            py - 24,
            iconW,
            iconH
        );

        //---------------------------------------------------------------
        //荷物の番号に対応した吹き出しを描画
        //配列は0から始まるため番号から1を引く
        //---------------------------------------------------------------
        this->res->deliveryImg->Draw(
            draw,
            deliverySrc[number_ - 1]
        );
    }

    //-------------------------------------------------------------------
    //勇者のアイテム欄を描画
    //-------------------------------------------------------------------
    void Object::Item_Render()
    {
        //アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        if (item == nullptr)
        {
            return;
        }

        if (item->res == nullptr ||
            item->res->itemImg == nullptr)
        {
            return;
        }

        //---------------------------------------------------------------
        //アイテム欄の描画位置
        //---------------------------------------------------------------
        int px = 1150;
        int py = 630;

        //---------------------------------------------------------------
        //アイテム欄の枠
        //---------------------------------------------------------------
        ML::Box2D frameSrc(
            300,
            530,
            425,
            375
        );

        ML::Box2D frameDraw(
            px,
            py,
            100,
            80
        );

        item->res->itemImg->Draw(
            frameDraw,
            frameSrc
        );

        //---------------------------------------------------------------
        //アイテムを持っていない場合
        //---------------------------------------------------------------
        if (!item->heroHasItem &&
            item->rouletteTimer <= 0)
        {
            return;
        }

        //---------------------------------------------------------------
        //アイテム画像の切り取り
        //---------------------------------------------------------------
        ML::Box2D itemSrc =
            item->GetItemSrc(item->heroItem);

        //---------------------------------------------------------------
        //アイテム欄の中にアイテムを描画
        //---------------------------------------------------------------
        ML::Box2D itemDraw(
            px + 20,
            py + 10,
            60,
            60
        );

        item->res->itemImg->Draw(
            itemDraw,
            itemSrc
        );
    }

    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
    //以下は基本的に変更不要なメソッド
    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★

    //-------------------------------------------------------------------
    //タスク生成窓口
    //-------------------------------------------------------------------
    Object::SP Object::Create(bool flagGameEnginePushBack_)
    {
        Object::SP ob = Object::SP(new Object());

        if (ob)
        {
            ob->me = ob;

            if (flagGameEnginePushBack_)
            {
                ge->PushBack(ob);//ゲームエンジンに登録
            }

            if (!ob->B_Initialize())
            {
                ob->Kill();//イニシャライズに失敗したらKill
            }

            return ob;
        }

        return nullptr;
    }

    //-------------------------------------------------------------------
    bool Object::B_Initialize()
    {
        return this->Initialize();
    }

    //-------------------------------------------------------------------
    Object::~Object()
    {
        this->B_Finalize();
    }

    bool Object::B_Finalize()
    {
        auto rtv = this->Finalize();

        return rtv;
    }

    //-------------------------------------------------------------------
    Object::Object()
    {
    }

    //-------------------------------------------------------------------
    //リソースクラスの生成
    //-------------------------------------------------------------------
    Resource::SP Resource::Create()
    {
        if (auto sp = instance.lock())
        {
            return sp;
        }
        else
        {
            sp = Resource::SP(new Resource());

            if (sp)
            {
                sp->Initialize();

                instance = sp;
            }

            return sp;
        }
    }

    //-------------------------------------------------------------------
    Resource::Resource()
    {
    }

    //-------------------------------------------------------------------
    Resource::~Resource()
    {
        this->Finalize();
    }
}
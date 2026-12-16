//----------------------------------------------------------------------
// 魔王の着払い：迷路マップ
// 外壁の内側に家を配置し、家の前には通路を確保する
//----------------------------------------------------------------------
#include "MyPG.h"
#include "Task_Board.h"
#include "Task_Item.h"
#include "Task_Player.h"
#include "randomLib.h"
#include <cmath>

namespace Board
{
    Resource::WP Resource::instance;

    //------------------------------------------------------------------
    // 画像の読み込み
    //------------------------------------------------------------------
    bool Resource::Initialize()
    {
        // 背景画像
        backImg = DG::Image::Create("./data/image/back.png");

        // 壁の画像
        img = DG::Image::Create("./data/image/MapChip.png");

        // 上側の家
        houseDown = DG::Image::Create("./data/image/House_Down.png");

        // 下側の家
        houseUp = DG::Image::Create("./data/image/House_Up.png");

        // 右側の家
        houseLeft = DG::Image::Create("./data/image/House_Left.png");

        // 左側の家
        houseRight = DG::Image::Create("./data/image/House_Right.png");

        // 配達先の青いマーカー
        moveImg = DG::Image::Create("./data/image/move.png");

        // 床・沼地の画像
        floorImg = DG::Image::Create("./data/image/Floor.png");

        return true;
    }

    //------------------------------------------------------------------
    // 画像の解放
    //------------------------------------------------------------------
    bool Resource::Finalize()
    {
        backImg.reset();
        img.reset();
        houseDown.reset();
        houseUp.reset();
        houseLeft.reset();
        houseRight.reset();
        moveImg.reset();
        floorImg.reset();

        return true;
    }

    //------------------------------------------------------------------
    // マップの初期化
    //------------------------------------------------------------------
    bool Object::Initialize()
    {
        // タスクの登録
        __super::Initialize(defGroupName, defName, true);

        // 画像の取得
        res = Resource::Create();

        // 描画優先度
        render2D_Priority[1] = 1.1f;

        // マップの左上位置
        boardX = 32;
        boardY = 144;

        // 1マス32ピクセル
        cellSize = 32;

        // 3種類からランダムに選択
        mapNumber = GetRandom(1, 3);

        // マップデータの作成
        Board_Initialize();

        // 配達先の初期化
        Delivery_Initialize();

        // マーカーのアニメーション
        moveCnt = 0;

        return true;
    }

    //------------------------------------------------------------------
    // マップデータの作成
    //------------------------------------------------------------------
    void Object::Board_Initialize()
    {
        // 共通部分を作成
        BaseMap_Initialize();

        // マップ1
        if (mapNumber == 1)
        {
            Map1_Initialize();
        }
        // マップ2
        else if (mapNumber == 2)
        {
            Map2_Initialize();
        }
        // マップ3
        else if (mapNumber == 3)
        {
            Map3_Initialize();
        }

        // 魔王の初期位置
        map[2][3] = 0;

        // 勇者の初期位置
        map[5][10] = 0;
    }

    //------------------------------------------------------------------
    // マップ共通部分の作成
    //------------------------------------------------------------------
    void Object::BaseMap_Initialize()
    {
        // 全マスを通路にする
        for (int y = 0; y < MAP_H; y++)
        {
            for (int x = 0; x < MAP_W; x++)
            {
                map[y][x] = 0;
            }
        }

        // 外周を壁で囲む
        for (int x = 0; x < MAP_W; x++)
        {
            map[0][x] = 1;
            map[MAP_H - 1][x] = 1;
        }

        for (int y = 0; y < MAP_H; y++)
        {
            map[y][0] = 1;
            map[y][MAP_W - 1] = 1;
        }

        // 上下の家の位置
        for (int i = 0; i < 5; i++)
        {
            houseX[i] = 5 + i * 6;
        }

        // マップ2では中央の家を右にずらす
        if (mapNumber == 2)
        {
            houseX[2] = 20;
        }

        // 上側と下側の家
        for (int i = 0; i < 5; i++)
        {
            int hx = houseX[i];

            for (int dx = 0; dx < 3; dx++)
            {
                map[1][hx + dx] = 1;
                map[2][hx + dx] = 1;

                map[12][hx + dx] = 1;
                map[13][hx + dx] = 1;
            }
        }

        // 左側と右側の家
        int sideRows[2] = { 4, 8 };

        for (int i = 0; i < 2; i++)
        {
            for (int dy = 0; dy < 2; dy++)
            {
                for (int x = 1; x <= 2; x++)
                {
                    map[sideRows[i] + dy][x] = 1;
                }

                for (int x = 35; x <= 36; x++)
                {
                    map[sideRows[i] + dy][x] = 1;
                }
            }
        }
    }

    //------------------------------------------------------------------
    // マップ1：通常ステージ
    //------------------------------------------------------------------
    void Object::Map1_Initialize()
    {
        int wallX[5] = { 7, 13, 19, 25, 31 };
        int wallY[2] = { 5, 9 };

        for (int iy = 0; iy < 2; iy++)
        {
            for (int ix = 0; ix < 5; ix++)
            {
                int x = wallX[ix];
                int y = wallY[iy];

                // 横方向の壁
                map[y][x] = 1;
                map[y][x + 1] = 1;

                // 壁の形を交互に変更
                if ((ix + iy) % 2 == 0)
                {
                    map[y + 1][x] = 1;
                }
                else
                {
                    map[y - 1][x + 1] = 1;
                }
            }
        }
    }

    //------------------------------------------------------------------
    // マップ2：ワープ迷路ステージ
    //------------------------------------------------------------------
    void Object::Map2_Initialize()
    {
        // 縦方向の壁
        int wallX[6] = { 6, 11, 16, 22, 27, 32 };

        for (int i = 0; i < 6; i++)
        {
            int x = wallX[i];

            for (int y = 4; y <= 10; y++)
            {
                // 中央の通路
                if (y == 7)
                {
                    continue;
                }

                // 壁の切れ目を交互に作る
                if (i % 2 == 0 && y == 5)
                {
                    continue;
                }

                if (i % 2 == 1 && y == 9)
                {
                    continue;
                }

                map[y][x] = 1;
            }
        }

        // 横方向の壁
        for (int i = 0; i < 5; i++)
        {
            int x = 7 + i * 6;

            for (int dx = 0; dx < 3; dx++)
            {
                // 上下のワープ通路を塞がない
                if (x + dx == 19)
                {
                    continue;
                }

                map[5][x + dx] = 1;
                map[9][x + dx] = 1;
            }
        }

        // 左右中央の通路
        for (int x = 0; x < MAP_W; x++)
        {
            map[7][x] = 0;
        }

        // 上下中央の通路
        for (int y = 0; y < MAP_H; y++)
        {
            map[y][19] = 0;
        }

        // 左右のワープ入口
        map[7][0] = 2;
        map[7][MAP_W - 1] = 2;

        // 上下のワープ入口
        map[0][19] = 2;
        map[MAP_H - 1][19] = 2;
    }

    //------------------------------------------------------------------
    // マップ3：沼地ステージ
    //------------------------------------------------------------------
    void Object::Map3_Initialize()
    {
        // 上下の家の手前に沼地を配置
        for (int i = 0; i < 5; i++)
        {
            int x = houseX[i];

            for (int dx = 0; dx < 3; dx++)
            {
                // 上側の家の手前
                map[4][x + dx] = 3;
                map[5][x + dx] = 3;

                // 下側の家の手前
                map[9][x + dx] = 3;
                map[10][x + dx] = 3;
            }
        }

        // 左右の家の手前に沼地を配置
        int sideRows[2] = { 4, 8 };

        for (int i = 0; i < 2; i++)
        {
            int y = sideRows[i];

            for (int dy = 0; dy < 2; dy++)
            {
                // 左側
                map[y + dy][4] = 3;
                map[y + dy][5] = 3;

                // 右側
                map[y + dy][32] = 3;
                map[y + dy][33] = 3;
            }
        }

        // 中央の沼地
        for (int y = 6; y <= 8; y++)
        {
            for (int x = 16; x <= 21; x++)
            {
                map[y][x] = 3;
            }
        }

        // 沼地の間に壁を配置
        for (int i = 0; i < 4; i++)
        {
            int x = 10 + i * 6;

            map[5][x] = 1;
            map[6][x] = 1;
            map[8][x] = 1;
            map[9][x] = 1;
        }
    }

    //------------------------------------------------------------------
    // 壁の判定
    //------------------------------------------------------------------
    bool Object::IsWall(int x, int y)
    {
        // マップの範囲外
        if (x < 0 || x >= MAP_W ||
            y < 0 || y >= MAP_H)
        {
            return true;
        }

        // 壁または家
        return map[y][x] == 1;
    }

    //------------------------------------------------------------------
    // 家の判定
    //------------------------------------------------------------------
    bool Object::IsHouse(int x, int y)
    {
        // 上下の家
        for (int i = 0; i < 5; i++)
        {
            int hx = houseX[i];

            if (x >= hx && x < hx + 3 &&
                ((y >= 1 && y <= 2) ||
                    (y >= 12 && y <= 13)))
            {
                return true;
            }
        }

        // 左右の家
        if (((x >= 1 && x <= 2) ||
            (x >= 35 && x <= 36)) &&
            ((y >= 4 && y <= 5) ||
                (y >= 8 && y <= 9)))
        {
            return true;
        }

        return false;
    }

    //------------------------------------------------------------------
    // 沼地の判定
    //------------------------------------------------------------------
    bool Object::IsMud(int x, int y)
    {
        if (x < 0 || x >= MAP_W ||
            y < 0 || y >= MAP_H)
        {
            return false;
        }

        return map[y][x] == 3;
    }

    //------------------------------------------------------------------
    // ワープ通路の判定
    //------------------------------------------------------------------
    bool Object::IsWarp(int x, int y)
    {
        if (mapNumber != 2)
        {
            return false;
        }

        if (x < 0 || x >= MAP_W ||
            y < 0 || y >= MAP_H)
        {
            return false;
        }

        return map[y][x] == 2;
    }

    //------------------------------------------------------------------
    // ワープ先の取得
    //------------------------------------------------------------------
    bool Object::GetWarpPoint(int x, int y, int& wx, int& wy)
    {
        if (!IsWarp(x, y))
        {
            return false;
        }

        // 左から右へ
        if (x == 0 && y == 7)
        {
            wx = MAP_W - 2;
            wy = 7;
            return true;
        }

        // 右から左へ
        if (x == MAP_W - 1 && y == 7)
        {
            wx = 1;
            wy = 7;
            return true;
        }

        // 上から下へ
        if (x == 19 && y == 0)
        {
            wx = 19;
            wy = MAP_H - 2;
            return true;
        }

        // 下から上へ
        if (x == 19 && y == MAP_H - 1)
        {
            wx = 19;
            wy = 1;
            return true;
        }

        return false;
    }

    //------------------------------------------------------------------
    // 配達先の初期化
    //------------------------------------------------------------------
    void Object::Delivery_Initialize()
    {
        // 上側と下側の家
        for (int i = 0; i < 5; i++)
        {
            deliveryX[i] = houseX[i] + 1;
            deliveryY[i] = 3;

            deliveryX[i + 5] = houseX[i] + 1;
            deliveryY[i + 5] = 11;
        }

        // 左側の家
        deliveryX[10] = 3;
        deliveryY[10] = 4;

        deliveryX[11] = 3;
        deliveryY[11] = 8;

        // 右側の家
        deliveryX[12] = 34;
        deliveryY[12] = 4;

        deliveryX[13] = 34;
        deliveryY[13] = 8;
    }

    //------------------------------------------------------------------
    // 配達先か確認
    //------------------------------------------------------------------
    bool Object::IsDeliveryPoint(int x, int y)
    {
        for (int i = 0; i < MAX_DELIVERY; i++)
        {
            if (deliveryX[i] == x &&
                deliveryY[i] == y)
            {
                return true;
            }
        }

        return false;
    }

    //------------------------------------------------------------------
    // 終了処理
    //------------------------------------------------------------------
    bool Object::Finalize()
    {
        res.reset();

        return true;
    }

    //------------------------------------------------------------------
    // 更新処理
    //------------------------------------------------------------------
    void Object::UpDate()
    {
        // マーカーのアニメーション
        moveCnt++;

        if (moveCnt >= 60)
        {
            moveCnt = 0;
        }
    }

    //------------------------------------------------------------------
    // 背景の描画
    //------------------------------------------------------------------
    void Object::Back_Render()
    {
        if (res == nullptr || res->backImg == nullptr)
        {
            return;
        }

        // 画面全体に背景を描画
        ML::Box2D dst(0, 0, 1280, 720);

        // back.pngの画像サイズ
        ML::Box2D src(0, 0, 1648, 928);

        res->backImg->Draw(dst, src);
    }

    //------------------------------------------------------------------
    // 床の描画
    //------------------------------------------------------------------
    void Object::Floor_Render()
    {
        if (res == nullptr || res->floorImg == nullptr)
        {
            return;
        }

        // Floor.png 1728×864
        // 左上：石畳
        // 右上：暗い石畳
        // 左下：草地・土
        // 右下：沼地
        ML::Box2D floorSrc[4] =
        {
            ML::Box2D(0, 0, 864, 432),
            ML::Box2D(864, 0, 864, 432),
            ML::Box2D(0, 432, 864, 432),
            ML::Box2D(864, 432, 864, 432)
        };

        // 床を1マスずつ描画
        for (int y = 0; y < MAP_H; y++)
        {
            for (int x = 0; x < MAP_W; x++)
            {
                // マップ番号から床を選択
                int num = mapNumber - 1;

                // 沼地の場合
                if (IsMud(x, y))
                {
                    num = 3;
                }

                ML::Box2D draw(
                    boardX + x * cellSize,
                    boardY + y * cellSize,
                    cellSize,
                    cellSize
                );

                res->floorImg->Draw(draw, floorSrc[num]);
            }
        }
    }

    //------------------------------------------------------------------
    // マップの描画
    //------------------------------------------------------------------
    void Object::Render2D_AF()
    {
        if (res == nullptr)
        {
            return;
        }

        // 背景を一番先に描画
        Back_Render();

        // 床を描画
        Floor_Render();

        //--------------------------------------------------------------
        // 外壁と迷路の壁を描画
        //--------------------------------------------------------------
        if (res->img != nullptr)
        {
            for (int y = 0; y < MAP_H; y++)
            {
                for (int x = 0; x < MAP_W; x++)
                {
                    // 壁でないマス
                    if (map[y][x] != 1)
                    {
                        continue;
                    }

                    // 家の場所には壁を描画しない
                    if (IsHouse(x, y))
                    {
                        continue;
                    }

                    ML::Box2D dst(
                        boardX + x * cellSize,
                        boardY + y * cellSize,
                        cellSize,
                        cellSize
                    );

                    ML::Box2D src(12, 74, 128, 135);

                    res->img->Draw(dst, src);
                }
            }
        }

        //--------------------------------------------------------------
        // 上側と下側の家を描画
        //--------------------------------------------------------------
        for (int i = 0; i < 5; i++)
        {
            int x = houseX[i];
            int px = boardX + x * cellSize;

            // 上側の家
            if (res->houseDown != nullptr)
            {
                ML::Box2D dst(
                    px,
                    boardY + cellSize,
                    3 * cellSize,
                    2 * cellSize
                );

                ML::Box2D src(0, 0, 260, 225);

                res->houseDown->Draw(dst, src);
            }

            // 下側の家
            if (res->houseUp != nullptr)
            {
                ML::Box2D dst(
                    px,
                    boardY + 12 * cellSize,
                    3 * cellSize,
                    2 * cellSize
                );

                ML::Box2D src(0, 0, 262, 246);

                res->houseUp->Draw(dst, src);
            }
        }

        //--------------------------------------------------------------
        // 左側と右側の家を描画
        //--------------------------------------------------------------
        int sideRows[2] = { 4, 8 };

        for (int i = 0; i < 2; i++)
        {
            int py = boardY + sideRows[i] * cellSize;

            // 左側の家
            if (res->houseRight != nullptr)
            {
                ML::Box2D dst(
                    boardX + cellSize,
                    py,
                    2 * cellSize,
                    2 * cellSize
                );

                ML::Box2D src(0, 0, 246, 241);

                res->houseRight->Draw(dst, src);
            }

            // 右側の家
            if (res->houseLeft != nullptr)
            {
                ML::Box2D dst(
                    boardX + 35 * cellSize,
                    py,
                    2 * cellSize,
                    2 * cellSize
                );

                ML::Box2D src(0, 0, 249, 237);

                res->houseLeft->Draw(dst, src);
            }
        }

        // 配達先のマーカーを描画
        Delivery_Render();
    }

    //------------------------------------------------------------------
    // 配達先の描画
    //------------------------------------------------------------------
    void Object::Delivery_Render()
    {
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        // マップ上にある荷物の配達先
        if (item != nullptr)
        {
            for (int i = 0; i < Item::Object::MAX_ITEMS; i++)
            {
                if (!item->items[i].active)
                {
                    continue;
                }

                if (item->items[i].type != Item::Item_Package)
                {
                    continue;
                }

                int x = item->items[i].deliveryX;
                int y = item->items[i].deliveryY;

                DeliverySquare_Render(x, y);
            }
        }

        if (player == nullptr)
        {
            return;
        }

        // 魔王が持っている1個目の荷物の配達先
        if (player->hasPackage)
        {
            DeliverySquare_Render(
                player->packageDeliveryX,
                player->packageDeliveryY
            );
        }

        // 魔王が持っている2個目の荷物の配達先
        if (player->hasPackage2)
        {
            DeliverySquare_Render(
                player->packageDeliveryX2,
                player->packageDeliveryY2
            );
        }
    }

    //------------------------------------------------------------------
    // 青いマーカーの描画
    //------------------------------------------------------------------
    void Object::DeliverySquare_Render(int x, int y)
    {
        if (res == nullptr || res->moveImg == nullptr)
        {
            return;
        }

        if (!IsDeliveryPoint(x, y))
        {
            return;
        }

        // マーカーの大きさを変化させる
        float angle = moveCnt / 60.0f * 3.14159265f * 2.0f;
        float wave = (1.0f - std::cos(angle)) / 2.0f;

        float minSize = cellSize * 0.5f;
        float maxSize = (float)cellSize;

        float drawSize =
            minSize + (maxSize - minSize) * wave;

        // マスの中心位置
        float centerX =
            boardX + x * cellSize + cellSize / 2.0f;

        float centerY =
            boardY + y * cellSize + cellSize / 2.0f;

        ML::Box2D dst(
            centerX - drawSize / 2.0f,
            centerY - drawSize / 2.0f,
            drawSize,
            drawSize
        );

        ML::Box2D src(0, 0, 64, 64);

        res->moveImg->Draw(dst, src);
    }

    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
    // 以下は基本的に変更不要
    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★

    //------------------------------------------------------------------
    // タスク生成
    //------------------------------------------------------------------
    Object::SP Object::Create(bool flagGameEnginePushBack_)
    {
        Object::SP ob = Object::SP(new Object());

        if (ob)
        {
            ob->me = ob;

            if (flagGameEnginePushBack_)
            {
                ge->PushBack(ob);
            }

            if (!ob->B_Initialize())
            {
                ob->Kill();
            }
        }

        return ob;
    }

    //------------------------------------------------------------------
    // 初期化呼び出し
    //------------------------------------------------------------------
    bool Object::B_Initialize()
    {
        return this->Initialize();
    }

    //------------------------------------------------------------------
    // デストラクタ
    //------------------------------------------------------------------
    Object::~Object()
    {
        this->B_Finalize();
    }

    //------------------------------------------------------------------
    // 終了処理呼び出し
    //------------------------------------------------------------------
    bool Object::B_Finalize()
    {
        return this->Finalize();
    }

    //------------------------------------------------------------------
    // コンストラクタ
    //------------------------------------------------------------------
    Object::Object()
    {
    }

    //------------------------------------------------------------------
    // リソース生成
    //------------------------------------------------------------------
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

    //------------------------------------------------------------------
    // リソースのコンストラクタ
    //------------------------------------------------------------------
    Resource::Resource()
    {
    }

    //------------------------------------------------------------------
    // リソースのデストラクタ
    //------------------------------------------------------------------
    Resource::~Resource()
    {
        this->Finalize();
    }
}
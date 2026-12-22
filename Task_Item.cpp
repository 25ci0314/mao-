#include "MyPG.h"
#include "Task_Item.h"
#include "Task_Board.h"
#include "Task_Player.h"
#include "Task_Game.h"
#include "Task_Enemy.h"
#include "randomLib.h"
#include "sound.h"

namespace Item
{
    Resource::WP Resource::instance;

    //-------------------------------------------------------------------
    //リソースの初期化
    //-------------------------------------------------------------------
    bool Resource::Initialize()
    {
        //荷物の画像
        img = DG::Image::Create("./data/image/Package.png");

        //勇者専用アイテムの画像
        itemImg = DG::Image::Create("./data/image/Item.png");

        return img != nullptr && itemImg != nullptr;
    }

    //-------------------------------------------------------------------
    //リソースの解放
    //-------------------------------------------------------------------
    bool Resource::Finalize()
    {
        img.reset();
        itemImg.reset();

        return true;
    }

    //-------------------------------------------------------------------
    //初期化
    //-------------------------------------------------------------------
    bool Object::Initialize()
    {
        __super::Initialize(defGroupName, defName, true);

        res = Resource::Create();

        if (res == nullptr)
        {
            return false;
        }

        render2D_Priority[1] = 0.95f;

        for (int i = 0; i < MAX_ITEMS; i++)
        {
            items[i].active = false;
            items[i].type = Item_Package;

            items[i].mapX = 0;
            items[i].mapY = 0;

            items[i].value = 0;
            items[i].number = 0;

            items[i].deliveryX = -1;
            items[i].deliveryY = -1;
        }

        removedPackageCount = 0;
        pendingPackageCount = 0;

        spawnTimer = 0;

        //勇者のアイテム
        heroHasItem = false;
        heroItem = Item_Bomb;

        //ルーレット
        rouletteTimer = 0;

        stopTimer = 0;
        speedTimer = 0;
        powerTimer = 0;

        //爆弾
        bombActive = false;

        bombX = -1;
        bombY = -1;

        bombTimer = 0;

        //最初の荷物を生成
        for (int i = 0; i < MAX_PACKAGE; i++)
        {
            if (!CreatePackage())
            {
                pendingPackageCount++;
            }
        }

        se::LoadFile ("se1", "./data/sound/se/bom.wav");
        se::LoadFile ("se2", "./data/sound/se/Timer.wav");
        se::LoadFile ("se6", "./data/sound/se/game_buff.wav");
        return true;
    }

    //-------------------------------------------------------------------
    //更新処理
    //-------------------------------------------------------------------
    void Object::UpDate()
    {
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName,
            Game::defName
        );

        //ゲーム終了後は更新しない
        if (game != nullptr)
        {
            if (game->gameEnd)
            {
                return;
            }
        }

        //生成できなかった荷物を再生成
        if (pendingPackageCount > 0)
        {
            if (CreatePackage())
            {
                pendingPackageCount--;
            }
        }

        //20秒ごとに勇者用アイテムを生成
        spawnTimer++;

        if (spawnTimer >= 1200)
        {
            spawnTimer = 0;

            CreateRandomItem();
        }

        //ルーレットの更新
        Roulette_Update();

        //停止時間
        if (stopTimer > 0)
        {
            stopTimer--;
    
        }

        if (stopTimer == 0)
        {
            se::Stop("se2");
        }
        //速度上昇時間
        if (speedTimer > 0)
        {
            speedTimer--;
        }

        //攻撃力上昇時間
        if (powerTimer > 0)
        {
            powerTimer--;
        }

        //爆弾の時間
        if (bombActive)
        {
            if (bombTimer > 0)
            {
                bombTimer--;
            }
        }
    }

    //-------------------------------------------------------------------
    //アイテム画像の切り取り範囲
    //Item.png 1536×1024
    //-------------------------------------------------------------------
    ML::Box2D Object::GetItemSrc(ItemType type)
    {
        //爆弾
        if (type == Item_Bomb)
        {
            return ML::Box2D(310, 120, 280, 350);
        }

        //停止
        else if (type == Item_Stop)
        {
            return ML::Box2D(590, 130, 280, 350);
        }

        //スピードアップ
        else if (type == Item_Speed)
        {
            return ML::Box2D(875, 175, 310, 300);
        }

        //攻撃力アップ
        else if (type == Item_Power)
        {
            return ML::Box2D(1190, 125, 310, 365);
        }

        //？マーク
        else if (type == Item_Question)
        {
            return ML::Box2D(30, 125, 290, 340);
        }

        return ML::Box2D(0, 0, 0, 0);
    }

    //-------------------------------------------------------------------
    //ルーレットの更新
    //-------------------------------------------------------------------
    void Object::Roulette_Update()
    {
        //ルーレットが動いていない
        if (rouletteTimer <= 0)
        {
            return;
        }

        rouletteTimer--;

        //ルーレット終了
        if (rouletteTimer == 0)
        {
            //4種類からランダムで決定
            int num = GetRandom(0, 3);

            heroItem = (ItemType)num;
            heroHasItem = true;

            return;
        }

        //5フレームごとに表示するアイテムを変更
        if (rouletteTimer % 5 == 0)
        {
            int num = (int)heroItem;

            num++;

            if (num >= 4)
            {
                num = 0;
            }

            heroItem = (ItemType)num;
        }
    }

    //-------------------------------------------------------------------
    //描画処理
    //-------------------------------------------------------------------
    void Object::Render2D_AF()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        if (board == nullptr)
        {
            return;
        }

        if (res == nullptr || res->img == nullptr)
        {
            return;
        }

        //荷物の画像切り取り位置
        ML::Box2D packageSrc[5] =
        {
            ML::Box2D(70, 180, 360, 360),
            ML::Box2D(475, 180, 375, 360),
            ML::Box2D(880, 180, 380, 360),
            ML::Box2D(1285, 180, 395, 360),
            ML::Box2D(1690, 180, 405, 360)
        };

        //---------------------------------------------------------------
        //マップ上の荷物・？マーク
        //---------------------------------------------------------------
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (!items[i].active)
            {
                continue;
            }

            float x =
                board->boardX +
                items[i].mapX * board->cellSize;

            float y =
                board->boardY +
                items[i].mapY * board->cellSize;

            //-----------------------------------------------------------
            //荷物
            //-----------------------------------------------------------
            if (items[i].type == Item_Package)
            {
                int number = items[i].number;

                if (number < 1 || number > 5)
                {
                    continue;
                }

                ML::Box2D draw(x + 2, y + 2, 28, 28);

                res->img->Draw(
                    draw,
                    packageSrc[number - 1]
                );
            }

            //-----------------------------------------------------------
            //？マーク
            //-----------------------------------------------------------
            else if (items[i].type == Item_Question)
            {
                if (res->itemImg != nullptr)
                {
                    ML::Box2D draw(
                        x + 2,
                        y + 2,
                        28,
                        28
                    );

                    ML::Box2D src =
                        GetItemSrc(Item_Question);

                    res->itemImg->Draw(draw, src);
                }
            }
        }

        //---------------------------------------------------------------
        //設置された爆弾
        //---------------------------------------------------------------
        if (bombActive && res->itemImg != nullptr)
        {
            float x =
                board->boardX +
                bombX * board->cellSize;

            float y =
                board->boardY +
                bombY * board->cellSize;

            ML::Box2D draw(
                x + 2,
                y + 2,
                28,
                28
            );

            ML::Box2D src = GetItemSrc(Item_Bomb);

            res->itemImg->Draw(draw, src);
        }

        if (player == nullptr)
        {
            return;
        }

        //---------------------------------------------------------------
        //魔王が持っている1個目の荷物
        //---------------------------------------------------------------
        if (player->hasPackage)
        {
            int number = player->packageNumber;

            if (number >= 1 && number <= 5)
            {
                ML::Box2D draw(
                    player->packagePosX + 2,
                    player->packagePosY + 2,
                    28,
                    28
                );

                res->img->Draw(
                    draw,
                    packageSrc[number - 1]
                );
            }
        }

        //---------------------------------------------------------------
        //魔王が持っている2個目の荷物
        //---------------------------------------------------------------
        if (player->hasPackage2)
        {
            int number = player->packageNumber2;

            if (number >= 1 && number <= 5)
            {
                ML::Box2D draw(
                    player->packagePosX2 + 2,
                    player->packagePosY2 + 2,
                    28,
                    28
                );

                res->img->Draw(
                    draw,
                    packageSrc[number - 1]
                );
            }
        }
    }

    //-------------------------------------------------------------------
    //終了処理
    //-------------------------------------------------------------------
    bool Object::Finalize()
    {
        res.reset();

        return true;
    }

    //-------------------------------------------------------------------
    //通路か確認
    //-------------------------------------------------------------------
    bool Object::IsRoad(int x, int y)
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return false;
        }

        //マップの範囲外
        if (x < 0 ||
            x >= Board::Object::MAP_W ||
            y < 0 ||
            y >= Board::Object::MAP_H)
        {
            return false;
        }

        //壁や家には生成できない
        if (board->IsWall(x, y))
        {
            return false;
        }

        //ワープ入口には生成できない
        if (board->IsWarp(x, y))
        {
            return false;
        }

        //沼地は通路として扱う
        return true;
    }

    //-------------------------------------------------------------------
    //アイテムを生成できる場所か確認
    //-------------------------------------------------------------------
    bool Object::CanSpawn(int x, int y)
    {
        //通路以外には生成できない
        if (!IsRoad(x, y))
        {
            return false;
        }

        //他のアイテムとの重複を確認
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (!items[i].active)
            {
                continue;
            }

            if (items[i].mapX == x &&
                items[i].mapY == y)
            {
                return false;
            }
        }

        //爆弾との重複を確認
        if (bombActive)
        {
            if (bombX == x && bombY == y)
            {
                return false;
            }
        }

        return true;
    }

    //-------------------------------------------------------------------
    //アイテムの生成場所を探す
    //-------------------------------------------------------------------
    bool Object::FindSpawnPoint(int& x, int& y)
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        auto enemy = ge->GetTask<Enemy::Object>(
            Enemy::defGroupName,
            Enemy::defName
        );

        if (board == nullptr)
        {
            return false;
        }

        int roadX[Board::Object::MAP_W * Board::Object::MAP_H];
        int roadY[Board::Object::MAP_W * Board::Object::MAP_H];

        int count = 0;

        for (int my = 0; my < Board::Object::MAP_H; my++)
        {
            for (int mx = 0; mx < Board::Object::MAP_W; mx++)
            {
                //生成できない場所
                if (!CanSpawn(mx, my))
                {
                    continue;
                }

                //配達先には生成しない
                if (board->IsDeliveryPoint(mx, my))
                {
                    continue;
                }

                //魔王の現在位置には生成しない
                if (player != nullptr)
                {
                    if (player->mapX == mx &&
                        player->mapY == my)
                    {
                        continue;
                    }

                    //魔王の移動先にも生成しない
                    if (player->moving)
                    {
                        if (player->targetX == mx &&
                            player->targetY == my)
                        {
                            continue;
                        }
                    }
                }

                //勇者の現在位置には生成しない
                if (enemy != nullptr)
                {
                    if (enemy->mapX == mx &&
                        enemy->mapY == my)
                    {
                        continue;
                    }

                    //勇者の移動先にも生成しない
                    if (enemy->moving)
                    {
                        if (enemy->targetX == mx &&
                            enemy->targetY == my)
                        {
                            continue;
                        }
                    }
                }

                roadX[count] = mx;
                roadY[count] = my;

                count++;
            }
        }

        //生成できる場所がない
        if (count <= 0)
        {
            return false;
        }

        //ランダムで生成場所を決定
        int num = GetRandom(0, count - 1);

        x = roadX[num];
        y = roadY[num];

        return true;
    }

    //-------------------------------------------------------------------
    //指定した番号の荷物が存在するか確認
    //-------------------------------------------------------------------
    bool Object::IsPackageNumber(int number_)
    {
        //マップ上の荷物
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (!items[i].active)
            {
                continue;
            }

            if (items[i].type != Item_Package)
            {
                continue;
            }

            if (items[i].number == number_)
            {
                return true;
            }
        }

        //魔王が持っている荷物
        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        if (player != nullptr)
        {
            //1個目と2個目の荷物を確認
            if (player->HasPackageNumber(number_))
            {
                return true;
            }
        }

        return false;
    }

    //-------------------------------------------------------------------
    //配達先が使用されているか確認
    //-------------------------------------------------------------------
    bool Object::IsDeliveryUsed(int x, int y)
    {
        //マップ上の荷物
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (!items[i].active)
            {
                continue;
            }

            if (items[i].type != Item_Package)
            {
                continue;
            }

            if (items[i].deliveryX == x &&
                items[i].deliveryY == y)
            {
                return true;
            }
        }

        //魔王が持っている荷物
        auto player = ge->GetTask<Player::Object>(
            Player::defGroupName,
            Player::defName
        );

        if (player != nullptr)
        {
            //1個目と2個目の配達先を確認
            if (player->HasDeliveryPoint(x, y))
            {
                return true;
            }
        }

        return false;
    }

    //-------------------------------------------------------------------
    //荷物の生成
    //-------------------------------------------------------------------
    bool Object::CreatePackage()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return false;
        }

        //---------------------------------------------------------------
        //使用されていない荷物番号を探す
        //---------------------------------------------------------------
        int number = 0;

        for (int i = 1; i <= MAX_PACKAGE; i++)
        {
            if (!IsPackageNumber(i))
            {
                number = i;

                break;
            }
        }

        //使用できる番号がない
        if (number == 0)
        {
            return false;
        }

        //---------------------------------------------------------------
        //使用されていない配達先を探す
        //---------------------------------------------------------------
        int deliveryX[Board::Object::MAX_DELIVERY];
        int deliveryY[Board::Object::MAX_DELIVERY];

        int count = 0;

        for (int i = 0; i < Board::Object::MAX_DELIVERY; i++)
        {
            int x = board->deliveryX[i];
            int y = board->deliveryY[i];

            //壁やワープ入口は配達先にしない
            if (!IsRoad(x, y))
            {
                continue;
            }

            //すでに使用されている配達先
            if (IsDeliveryUsed(x, y))
            {
                continue;
            }

            deliveryX[count] = x;
            deliveryY[count] = y;

            count++;
        }

        if (count <= 0)
        {
            return false;
        }

        //配達先をランダムで決定
        int deliveryNum = GetRandom(0, count - 1);

        //---------------------------------------------------------------
        //荷物を生成
        //---------------------------------------------------------------
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (items[i].active)
            {
                continue;
            }

            int x;
            int y;

            if (!FindSpawnPoint(x, y))
            {
                return false;
            }

            items[i].type = Item_Package;

            items[i].mapX = x;
            items[i].mapY = y;

            //荷物の初期価値
            items[i].value = 1500;

            items[i].number = number;

            //配達先
            items[i].deliveryX = deliveryX[deliveryNum];
            items[i].deliveryY = deliveryY[deliveryNum];

            items[i].active = true;

            return true;
        }

        return false;
    }

    //-------------------------------------------------------------------
    //勇者用アイテムをランダム生成
    //-------------------------------------------------------------------
    void Object::CreateRandomItem()
    {
        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (items[i].active)
            {
                continue;
            }

            int x;
            int y;

            if (!FindSpawnPoint(x, y))
            {
                return;
            }

            //生成時は？マークにする
            items[i].type = Item_Question;

            items[i].mapX = x;
            items[i].mapY = y;

            items[i].value = 0;
            items[i].number = 0;

            items[i].deliveryX = -1;
            items[i].deliveryY = -1;

            items[i].active = true;

            return;
        }
    }

    //-------------------------------------------------------------------
    //荷物が配達・破壊された場合
    //-------------------------------------------------------------------
    void Object::RemovePackage()
    {
        removedPackageCount++;

        //荷物が2個なくなったら3個生成
        if (removedPackageCount >= 3)
        {
            removedPackageCount -= 4;

            pendingPackageCount += 4;
        }
    }

    //-------------------------------------------------------------------
    //勇者のアイテム取得
    //-------------------------------------------------------------------
    void Object::PickupHeroItem(int x, int y)
    {
        //すでにアイテムを持っている場合
        if (heroHasItem)
        {
            return;
        }

        //ルーレット中は取得できない
        if (rouletteTimer > 0)
        {
            return;
        }

        for (int i = 0; i < MAX_ITEMS; i++)
        {
            if (!items[i].active)
            {
                continue;
            }

            //？マーク以外は取得できない
            if (items[i].type != Item_Question)
            {
                continue;
            }

            //勇者の位置とアイテムの位置が一致
            if (items[i].mapX == x &&
                items[i].mapY == y)
            {
                //盤面の？マークを消す
                items[i].active = false;

                //最初に表示するアイテム
                heroItem = Item_Bomb;

                //2秒間ルーレット
                rouletteTimer = 120;

                return;
            }
        }
    }

    //-------------------------------------------------------------------
    //勇者のアイテム使用
    //-------------------------------------------------------------------
    void Object::UseHeroItem(int x, int y)
    {
        //ルーレット中は使用できない
        if (rouletteTimer > 0)
        {
            return;
        }

        //アイテムを持っていない
        if (!heroHasItem)
        {
            return;
        }

        //---------------------------------------------------------------
        //爆弾
        //---------------------------------------------------------------
        if (heroItem == Item_Bomb)
        {
            //すでに爆弾が設置されている
            if (bombActive)
            {
                return;
            }

            //壁やワープ入口には爆弾を設置できない
            if (!IsRoad(x, y))
            {
                return;
            }

            bombActive = true;

            bombX = x;
            bombY = y;

            //3秒後に爆発
            bombTimer = 180;
        }

        //---------------------------------------------------------------
        //魔王の停止
        //---------------------------------------------------------------
        else if (heroItem == Item_Stop)
        {
            //3秒間停止
            stopTimer = 180;
            se::Play ("se2");
        }

        //---------------------------------------------------------------
        //勇者の移動速度上昇
        //---------------------------------------------------------------
        else if (heroItem == Item_Speed)
        {
            //10秒間速度上昇
            speedTimer = 600;
            se::Play ("se6");
        }

        //---------------------------------------------------------------
        //勇者の攻撃力上昇
        //---------------------------------------------------------------
        else if (heroItem == Item_Power)
        {
            //10秒間攻撃力上昇
            powerTimer = 600;
            se::Play ("se6");
        }

        //アイテムを消費
        heroHasItem = false;
    }

    //-------------------------------------------------------------------
    //爆弾の爆発判定
    //-------------------------------------------------------------------
    bool Object::CheckBombExplosion(int x, int y)
    {
        //爆弾が設置されていない
        if (!bombActive)
        {
            return false;
        }

        //爆発までの時間が残っている
        if (bombTimer > 0)
        {
            return false;
        }

        //マップタスクを取得
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        if (board == nullptr)
        {
            return false;
        }

        //魔王に爆発が当たったか
        bool hit = false;

        //---------------------------------------------------------------
        //爆弾の中心の当たり判定
        //---------------------------------------------------------------
        if (bombX == x && bombY == y)
        {
            hit = true;
        }

        //---------------------------------------------------------------
        //爆弾の中心の爆発エフェクト
        //---------------------------------------------------------------
        float centerX =
            board->boardX +
            bombX * board->cellSize +
            board->cellSize / 2;

        float centerY =
            board->boardY +
            bombY * board->cellSize +
            board->cellSize / 2;

        ge->CreateEffect(
            1,
            ML::Vec2(centerX, centerY)
        );

        //---------------------------------------------------------------
        //上下左右の移動方向
        //---------------------------------------------------------------
        //上・下・左・右
        int dx[4] = { 0, 0, -1, 1 };
        int dy[4] = { -1, 1, 0, 0 };

        //---------------------------------------------------------------
        //上下左右に爆発を広げる
        //---------------------------------------------------------------
        for (int i = 0; i < 4; i++)
        {
            //爆弾の隣のマス
            int nx = bombX + dx[i];
            int ny = bombY + dy[i];

            //壁に当たるまで爆発を広げる
            while (true)
            {
                //-------------------------------------------------------
                //マップの範囲外か確認
                //-------------------------------------------------------
                if (nx < 0 ||
                    nx >= Board::Object::MAP_W ||
                    ny < 0 ||
                    ny >= Board::Object::MAP_H)
                {
                    break;
                }

                //-------------------------------------------------------
                //壁や家に当たった場合
                //-------------------------------------------------------
                if (board->IsWall(nx, ny))
                {
                    break;
                }

                //-------------------------------------------------------
                //ワープ入口に到達した場合
                //-------------------------------------------------------
                //ワープ先まで爆発を伝えない
                if (board->IsWarp(nx, ny))
                {
                    break;
                }

                //-------------------------------------------------------
                //魔王への当たり判定
                //-------------------------------------------------------
                if (x == nx && y == ny)
                {
                    hit = true;
                }

                //-------------------------------------------------------
                //爆発エフェクトの描画位置
                //-------------------------------------------------------
                float px =
                    board->boardX +
                    nx * board->cellSize +
                    board->cellSize / 2;

                float py =
                    board->boardY +
                    ny * board->cellSize +
                    board->cellSize / 2;

                //-------------------------------------------------------
                //爆発エフェクトを生成
                //-------------------------------------------------------
                ge->CreateEffect(
                    1,
                    ML::Vec2(px, py)
                );

                //-------------------------------------------------------
                //次のマスに進む
                //-------------------------------------------------------
                nx += dx[i];
                ny += dy[i];
            }
        }

        //爆弾のSE
        se::Play("se1");
        //---------------------------------------------------------------
        //爆発した爆弾を消す
        //---------------------------------------------------------------
        bombActive = false;

        bombX = -1;
        bombY = -1;

        bombTimer = 0;

        //魔王に爆発が当たったか返す
        return hit;
    }

    //-------------------------------------------------------------------
    //魔王が停止中か確認
    //-------------------------------------------------------------------
    bool Object::IsStopped()
    {
        return stopTimer > 0;
    }

    //-------------------------------------------------------------------
    //勇者が速度上昇中か確認
    //-------------------------------------------------------------------
    bool Object::IsSpeedUp()
    {
        return speedTimer > 0;
    }

    //-------------------------------------------------------------------
    //勇者が攻撃力上昇中か確認
    //-------------------------------------------------------------------
    bool Object::IsPowerUp()
    {
        return powerTimer > 0;
    }

    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
    //以下は基本的に変更不要
    //★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★

    //-------------------------------------------------------------------
    //タスク生成
    //-------------------------------------------------------------------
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

                return nullptr;
            }

            return ob;
        }

        return nullptr;
    }

    //-------------------------------------------------------------------
    //初期化呼び出し
    //-------------------------------------------------------------------
    bool Object::B_Initialize()
    {
        return this->Initialize();
    }

    //-------------------------------------------------------------------
    //デストラクタ
    //-------------------------------------------------------------------
    Object::~Object()
    {
        this->B_Finalize();
    }

    //-------------------------------------------------------------------
    //終了処理呼び出し
    //-------------------------------------------------------------------
    bool Object::B_Finalize()
    {
        return this->Finalize();
    }

    //-------------------------------------------------------------------
    //コンストラクタ
    //-------------------------------------------------------------------
    Object::Object()
    {
    }

    //-------------------------------------------------------------------
    //リソース生成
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
                if (!sp->Initialize())
                {
                    return nullptr;
                }

                instance = sp;
            }

            return sp;
        }
    }

    //-------------------------------------------------------------------
    //リソースのコンストラクタ
    //-------------------------------------------------------------------
    Resource::Resource()
    {
    }

    //-------------------------------------------------------------------
    //リソースのデストラクタ
    //-------------------------------------------------------------------
    Resource::~Resource()
    {
        this->Finalize();
    }
}
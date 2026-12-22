//-------------------------------------------------------------------
//魔王プレイヤー
//-------------------------------------------------------------------
#include "MyPG.h"
#include "Task_Player.h"
#include "Task_Board.h"
#include "Task_Item.h"
#include "Task_Game.h"
#include "Task_Enemy.h"
#include "sound.h"
#include <cmath>
#include "Task_StartTimer.h"

namespace Player
{
    Resource::WP Resource::instance;

    //-------------------------------------------------------------------
    //リソースの初期化
    //-------------------------------------------------------------------
    bool Resource::Initialize()
    {
        this->img = DG::Image::Create("./data/image/player.png");
        this->horseImg = DG::Image::Create("./data/image/player_horse.png");
        this->dragonImg = DG::Image::Create("./data/image/player_dragon.png");
        this->deliveryGaugeImg = DG::Image::Create("./data/image/DeliveryGauge.png");
        
        
        se::LoadFile("money", "./data/sound/se/Money.wav");
        se::SetVolume("money", 100);

        return true;
    }

    //-------------------------------------------------------------------
    //リソースの解放
    //-------------------------------------------------------------------
    bool Resource::Finalize()
    {
        this->img.reset();
        this->horseImg.reset();
        this->dragonImg.reset();
        this->deliveryGaugeImg.reset();

        return true;
    }

    //-------------------------------------------------------------------
    //プレイヤーの初期化
    //-------------------------------------------------------------------
    bool Object::Initialize()
    {
        __super::Initialize(defGroupName, defName, true);

        this->res = Resource::Create();

        //初期位置
        mapX = 3;
        mapY = 2;

        posX = 32.0f + mapX * 32.0f;
        posY = 144.0f + mapY * 32.0f;

        targetX = mapX;
        targetY = mapY;

        moving = false;

        inputX = 0;
        inputY = 0;

        direction = 0;

        animFrame = 0;
        animCnt = 0;

        //移動モード
        moveMode = MoveMode::Foot;

        Mode_Initialize();

        speed = 3.0f;

        //ドラゴン飛行関係
        flying = false;
        flyTimer = 0;
        flyCoolTimer = 0;

        //ドラゴン飛行エフェクト
        windEffect = nullptr;

        //配達時間関係
        delivering = false;
        deliveryTimer = 0;
        deliveringNumber = 0;

        //荷物の初期化
        ClearPackage(0);
        ClearPackage(1);

        //荷物の追従位置
        ResetPackageFollow();

        //荷物の再取得防止
        dropLock = false;
        dropX = -1;
        dropY = -1;

        //荷物操作の先行入力
        packageInput = false;

        //被弾関係
        damageSpeedTimer = 0;
        invincibleTimer = 0;

        UpdateSpeed();

        //描画優先順位
        render2D_Priority[1] = .9f;

        //ゲームスタートフラグ初期化
        this->gameStart = false;

        return true;
    }

    //-------------------------------------------------------------------
    //ゲームモードを取得
    //-------------------------------------------------------------------
    void Object::Mode_Initialize()
    {
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName, Game::defName);

        if (game == nullptr)
        {
            moveMode = MoveMode::Foot;
            return;
        }

        //馬車モード
        if (game->IsHorseMode())
        {
            moveMode = MoveMode::Horse;
        }
        //ドラゴンモード
        else if (game->IsDoragonMode())
        {
            moveMode = MoveMode::Doragon;
        }
        //徒歩モード
        else
        {
            moveMode = MoveMode::Foot;
        }
    }

    //-------------------------------------------------------------------
    //馬車モードか
    //-------------------------------------------------------------------
    bool Object::IsHorseMode()
    {
        return moveMode == MoveMode::Horse;
    }

    //-------------------------------------------------------------------
    //ドラゴンモードか
    //-------------------------------------------------------------------
    bool Object::IsDoragonMode()
    {
        return moveMode == MoveMode::Doragon;
    }

    //-------------------------------------------------------------------
    //移動速度の更新
    //-------------------------------------------------------------------
    void Object::UpdateSpeed()
    {
        //馬車モード
        if (IsHorseMode())
        {
            //荷物を2個持っている場合
            if (hasPackage && hasPackage2)
            {
                speed = 1.7f;
            }
            else if (hasPackage)
            {
                speed = 2.6;
            }
            else
            {
                speed = 3.4f;
            }
        }
        else if (IsDoragonMode())
        {
            speed = 3.0f;
        }
        //徒歩
        else
        {
            speed = 3.3f;
        }

        //被弾後は一時的に移動速度を上げる
        if (damageSpeedTimer > 0)
        {
            speed += 1.0f;
        }

        //沼地では移動速度を半分にする
        if (IsMovingOnMud())
        {
            speed *= 0.5f;
        }
    }

    //-------------------------------------------------------------------
    //沼地を移動しているか
    //-------------------------------------------------------------------
    bool Object::IsMovingOnMud()
    {
        //飛行中は沼地の影響を受けない
        if (flying)
        {
            return false;
        }

        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (board == nullptr)
        {
            return false;
        }

        //現在位置が沼地
        if (board->IsMud(mapX, mapY))
        {
            return true;
        }

        //移動先が沼地
        if (moving && board->IsMud(targetX, targetY))
        {
            return true;
        }

        return false;
    }

    //-------------------------------------------------------------------
    //指定したマスへ移動できるか
    //-------------------------------------------------------------------
    bool Object::CanMoveTo(int x, int y)
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (board == nullptr)
        {
            return false;
        }

        //マップの範囲外には移動できない
        if (x < 0 || x >= Board::Object::MAP_W ||
            y < 0 || y >= Board::Object::MAP_H)
        {
            return false;
        }

        //ワープ通路には移動できる
        if (board->IsWarp(x, y))
        {
            return true;
        }

        //ワープ通路以外の外周には移動できない
        if (x == 0 || x == Board::Object::MAP_W - 1 ||
            y == 0 || y == Board::Object::MAP_H - 1)
        {
            return false;
        }

        //飛行中は壁や家を通過できる
        if (flying)
        {
            return true;
        }

        return !board->IsWall(x, y);
    }

    //-------------------------------------------------------------------
    //ワープ処理
    //-------------------------------------------------------------------
    void Object::Warp_Update()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (board == nullptr)
        {
            return;
        }

        int wx;
        int wy;

        //ワープ通路でなければ処理しない
        if (!board->GetWarpPoint(mapX, mapY, wx, wy))
        {
            return;
        }

        //ワープ先が壁の場合
        if (board->IsWall(wx, wy))
        {
            return;
        }

        //ワープ先のマップ座標
        mapX = wx;
        mapY = wy;

        targetX = mapX;
        targetY = mapY;

        //ワープ先の表示座標
        posX = board->boardX + mapX * board->cellSize;
        posY = board->boardY + mapY * board->cellSize;

        moving = false;

        //荷物も一緒にワープさせる
        ResetPackageFollow();

        //移動速度を更新
        UpdateSpeed();
    }

    //-------------------------------------------------------------------
    //荷物の追従位置をリセット
    //-------------------------------------------------------------------
    void Object::ResetPackageFollow()
    {
        for (int i = 0; i < FOLLOW_MAX; i++)
        {
            followX[i] = posX;
            followY[i] = posY;
        }

        packagePosX = posX;
        packagePosY = posY;

        packagePosX2 = posX;
        packagePosY2 = posY;
    }

    //-------------------------------------------------------------------
    //飛行開始
    //-------------------------------------------------------------------
    void Object::StartFly()
    {
        //ドラゴンモード以外では飛行できない
        if (!IsDoragonMode())
        {
            return;
        }

        //すでに飛行中
        if (flying)
        {
            return;
        }

        //クールタイム中
        if (flyCoolTimer > 0)
        {
            return;
        }

        //配達中の場合はキャンセル
        CancelDelivery();

        //荷物操作の予約を解除
        packageInput = false;

        flying = true;

        //飛行時間5秒
        flyTimer = 300;

        UpdateSpeed();
    }

    //-------------------------------------------------------------------
    //飛行時間の更新
    //-------------------------------------------------------------------
    void Object::UpdateFly()
    {
        //飛行中
        if (flying)
        {
            if (flyTimer > 0)
            {
                flyTimer--;
            }

            //飛行時間終了
            if (flyTimer <= 0)
            {
                EndFly();
            }
        }
        //地上にいる場合
        else
        {
            if (flyCoolTimer > 0)
            {
                flyCoolTimer--;
            }
        }
    }

    //-------------------------------------------------------------------
    //飛行終了
    //-------------------------------------------------------------------
    void Object::EndFly()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (board == nullptr)
        {
            return;
        }

        //現在の表示位置に最も近い通路を探す
        int bestX = mapX;
        int bestY = mapY;

        float bestDistance = 1000000000.0f;

        bool found = false;

        for (int y = 1; y < Board::Object::MAP_H - 1; y++)
        {
            for (int x = 1; x < Board::Object::MAP_W - 1; x++)
            {
                //壁や家には着地できない
                if (board->IsWall(x, y))
                {
                    continue;
                }

                float px = board->boardX + x * board->cellSize;
                float py = board->boardY + y * board->cellSize;

                float dx = px - posX;
                float dy = py - posY;

                float distance = dx * dx + dy * dy;

                //現在位置に近い通路を記録
                if (distance < bestDistance)
                {
                    bestDistance = distance;

                    bestX = x;
                    bestY = y;

                    found = true;
                }
            }
        }

        //着地できる通路がない場合
        if (!found)
        {
            return;
        }

        //着地処理
        mapX = bestX;
        mapY = bestY;

        targetX = mapX;
        targetY = mapY;

        posX = board->boardX + mapX * board->cellSize;
        posY = board->boardY + mapY * board->cellSize;

        moving = false;
        flying = false;
        flyTimer = 0;

        //着地後からクールタイム開始（30秒）
        flyCoolTimer = 1800;

        //荷物の追従位置を修正
        ResetPackageFollow();

        UpdateSpeed();
    }

    //-------------------------------------------------------------------
    //飛行中か
    //-------------------------------------------------------------------
    bool Object::IsFlying()
    {
        return flying;
    }
    //-------------------------------------------------------------------
    //ドラゴン飛行エフェクトの更新
    //-------------------------------------------------------------------
    void Object::Wind_Update()
    {
        //飛行中以外はエフェクトを終了する
        if (!IsDoragonMode() || !flying)
        {
            Wind_End();
            return;
        }

        //ドラゴンの表示位置
        float effectX = posX + 16.0f;
        float effectY = posY + 5.0f;

        //風のエフェクトを生成する
        if (windEffect == nullptr)
        {
            windEffect = ge->CreateEffect(
                12,
                ML::Vec2(effectX, effectY)
            );
        }

        //ドラゴンの位置に追従する
        if (windEffect != nullptr)
        {
            windEffect->pos.x = effectX;
            windEffect->pos.y = effectY;
        }
    }

    //-------------------------------------------------------------------
    //ドラゴン飛行エフェクトの終了
    //-------------------------------------------------------------------
    void Object::Wind_End()
    {
        if (windEffect != nullptr)
        {
            windEffect->Kill();
            windEffect.reset();
        }
    }
    //-------------------------------------------------------------------
    //無敵時間中か
    //-------------------------------------------------------------------
    bool Object::IsInvincible()
    {
        return invincibleTimer > 0;
    }

    //-------------------------------------------------------------------
    //荷物操作の先行入力
    //-------------------------------------------------------------------
    void Object::PackageInput_Update()
    {
        //入力が予約されていない場合
        if (!packageInput)
        {
            return;
        }

        //飛行中・配達中は予約を解除
        if (flying || delivering)
        {
            packageInput = false;
            return;
        }

        //移動中は次のマスに到着するまで待つ
        if (moving)
        {
            return;
        }

        //荷物操作を実行
        packageInput = false;

        PackageControl();
    }

    //-------------------------------------------------------------------
    //毎フレーム更新
    //-------------------------------------------------------------------
    void Object::UpDate()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName, Game::defName);

        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName, Item::defName);

        auto st = ge->GetTask<StartTimer::Object>(
            StartTimer::defGroupName,
            StartTimer::defName
        );

        if (st == nullptr) {
            this->gameStart = true;
        }

        if (board == nullptr)
        {
            Wind_End();
            return;
        }

        //ゲーム終了後は操作しない
        if (game != nullptr && game->gameEnd)
        {
            CancelDelivery();
            packageInput = false;

            //風のエフェクトを終了する
            Wind_End();

            return;
        }

        auto inp = ge->in1->GetState();
        if (this->gameStart) {
            //飛行関係
            UpdateFly();

            //B2ボタンで飛行開始
            if (inp.B2.down)
            {
                StartFly();
            }

            //被弾後の速度上昇時間
            if (damageSpeedTimer > 0)
            {
                damageSpeedTimer--;
            }

            //無敵時間
            if (invincibleTimer > 0)
            {
                invincibleTimer--;
            }

            UpdateSpeed();

            //停止アイテム
            bool stopped = false;

            if (item != nullptr)
            {
                if (item->IsStopped() && !flying)
                {
                    stopped = true;
                }
            }

            //停止アイテム使用中以外
            if (!stopped)
            {
                //移動中でも荷物操作を受け付ける
                if (inp.B1.down && !flying && !delivering)
                {
                    if (GetPackageCount() > 0)
                    {
                        packageInput = true;
                    }
                }

                //停止している場合はすぐに荷物操作
                PackageInput_Update();

                //配達中以外は移動入力を受け付ける
                if (!delivering)
                {
                    //移動入力
                    if (inp.LStick.BL.on)
                    {
                        inputX = -1;
                        inputY = 0;
                    }
                    else if (inp.LStick.BR.on)
                    {
                        inputX = 1;
                        inputY = 0;
                    }
                    else if (inp.LStick.BU.on)
                    {
                        inputX = 0;
                        inputY = -1;
                    }
                    else if (inp.LStick.BD.on)
                    {
                        inputX = 0;
                        inputY = 1;
                    }

                    //次の移動先を決定
                    if (!moving)
                    {
                        //下向き
                        if (inputY == 1)
                        {
                            direction = 0;
                        }
                        //左向き
                        else if (inputX == -1)
                        {
                            direction = 1;
                        }
                        //右向き
                        else if (inputX == 1)
                        {
                            direction = 2;
                        }
                        //上向き
                        else if (inputY == -1)
                        {
                            direction = 3;
                        }

                        int nx = mapX + inputX;
                        int ny = mapY + inputY;

                        if (inputX != 0 || inputY != 0)
                        {
                            if (CanMoveTo(nx, ny))
                            {
                                targetX = nx;
                                targetY = ny;

                                moving = true;
                            }
                        }
                    }
                }

                //移動先の沼地を考慮して速度を更新
                UpdateSpeed();

                //移動処理
                if (moving)
                {
                    float goalX = board->boardX + targetX * board->cellSize;
                    float goalY = board->boardY + targetY * board->cellSize;

                    //右移動
                    if (posX < goalX)
                    {
                        posX += speed;

                        if (posX > goalX)
                        {
                            posX = goalX;
                        }
                    }
                    //左移動
                    else if (posX > goalX)
                    {
                        posX -= speed;

                        if (posX < goalX)
                        {
                            posX = goalX;
                        }
                    }

                    //下移動
                    if (posY < goalY)
                    {
                        posY += speed;

                        if (posY > goalY)
                        {
                            posY = goalY;
                        }
                    }
                    //上移動
                    else if (posY > goalY)
                    {
                        posY -= speed;

                        if (posY < goalY)
                        {
                            posY = goalY;
                        }
                    }

                    //次のマスに到着
                    if (posX == goalX && posY == goalY)
                    {
                        mapX = targetX;
                        mapY = targetY;

                        moving = false;

                        //ワープ処理
                        Warp_Update();

                        //予約されていた荷物操作を実行
                        PackageInput_Update();

                        UpdateSpeed();
                    }
                }

                //置いた荷物の再取得防止
                if (dropLock)
                {
                    if (mapX != dropX || mapY != dropY)
                    {
                        dropLock = false;
                    }
                }

                //荷物取得
                if (!flying && !dropLock)
                {
                    if (GetPackageCount() < GetMaxPackage())
                    {
                        PickupPackage();
                    }
                }

                //荷物の追従
                PackageFollow();
            }
            else
            {
                //停止中は荷物操作の予約を解除
                packageInput = false;
            }

            //勇者の攻撃判定
            auto enemy = ge->GetTask<Enemy::Object>(
                Enemy::defGroupName, Enemy::defName);

            if (enemy != nullptr)
            {
                if (enemy->CheckAttackHit(posX, posY, IsFlying()))
                {
                    bool powerUp = false;

                    if (item != nullptr)
                    {
                        powerUp = item->IsPowerUp();
                    }

                    TakeDamage(powerUp);
                }
            }

            //爆弾の判定
            if (item != nullptr)
            {
                if (item->CheckBombExplosion(mapX, mapY))
                {
                    if (!flying)
                    {
                        TakeDamage(item->IsPowerUp());
                    }
                }
            }

            //攻撃判定の後に配達を処理する
            UpdateDelivery();

            //ドラゴン飛行エフェクトの更新
            Wind_Update();

            //停止中・配達中はアニメーションを止める
            if (stopped || delivering)
            {
                animCnt = 0;
                animFrame = 0;
                return;
            }

            //アニメーション
            bool canContinue = false;

            if (inputX != 0 || inputY != 0)
            {
                canContinue = CanMoveTo(
                    mapX + inputX, mapY + inputY);
            }

            //通常のアニメーション速度
            int animSpeed = 3;

            //ドラゴンのアニメーション速度
            if (IsDoragonMode())
            {
                animSpeed = 6;
            }

            //沼地ではアニメーションも遅くする
            if (IsMovingOnMud())
            {
                animSpeed *= 2;
            }

            //移動中または飛行中
            if (moving || canContinue || flying)
            {
                animCnt++;

                if (animCnt >= animSpeed)
                {
                    animCnt = 0;
                    animFrame++;

                    if (animFrame >= 4)
                    {
                        animFrame = 0;
                    }
                }
            }
            else
            {
                animCnt = 0;
                animFrame = 0;
            }
        }
    }

    //-------------------------------------------------------------------
    //持っている荷物の数
    //-------------------------------------------------------------------
    int Object::GetPackageCount()
    {
        int count = 0;

        if (hasPackage)
        {
            count++;
        }

        if (hasPackage2)
        {
            count++;
        }

        return count;
    }

    //-------------------------------------------------------------------
    //最大荷物数
    //-------------------------------------------------------------------
    int Object::GetMaxPackage()
    {
        //馬車は2個まで持てる
        if (IsHorseMode())
        {
            return 2;
        }

        //徒歩・ドラゴンは1個まで
        return 1;
    }

    //-------------------------------------------------------------------
    //指定した番号の荷物を持っているか
    //-------------------------------------------------------------------
    bool Object::HasPackageNumber(int number)
    {
        //1個目の荷物
        if (hasPackage && packageNumber == number)
        {
            return true;
        }

        //2個目の荷物
        if (hasPackage2 && packageNumber2 == number)
        {
            return true;
        }

        return false;
    }

    //-------------------------------------------------------------------
    //指定した配達先の荷物を持っているか
    //-------------------------------------------------------------------
    bool Object::HasDeliveryPoint(int x, int y)
    {
        //1個目の荷物
        if (hasPackage)
        {
            if (packageDeliveryX == x && packageDeliveryY == y)
            {
                return true;
            }
        }

        //2個目の荷物
        if (hasPackage2)
        {
            if (packageDeliveryX2 == x && packageDeliveryY2 == y)
            {
                return true;
            }
        }

        return false;
    }

    //-------------------------------------------------------------------
    //荷物の情報を消す
    //-------------------------------------------------------------------
    void Object::ClearPackage(int slot)
    {
        //1個目の荷物
        if (slot == 0)
        {
            hasPackage = false;

            packageValue = 0;
            packageNumber = 0;

            packageDeliveryX = -1;
            packageDeliveryY = -1;

            packagePosX = posX;
            packagePosY = posY;
        }
        //2個目の荷物
        else if (slot == 1)
        {
            hasPackage2 = false;

            packageValue2 = 0;
            packageNumber2 = 0;

            packageDeliveryX2 = -1;
            packageDeliveryY2 = -1;

            packagePosX2 = posX;
            packagePosY2 = posY;
        }
    }

    //-------------------------------------------------------------------
    //荷物を整理
    //-------------------------------------------------------------------
    void Object::SortPackage()
    {
        //1個目がなくなった場合
        //2個目を1個目に移動する
        if (!hasPackage && hasPackage2)
        {
            hasPackage = true;

            packageValue = packageValue2;
            packageNumber = packageNumber2;

            packageDeliveryX = packageDeliveryX2;
            packageDeliveryY = packageDeliveryY2;

            packagePosX = packagePosX2;
            packagePosY = packagePosY2;

            ClearPackage(1);
        }

        UpdateSpeed();
    }

    //-------------------------------------------------------------------
    //荷物の操作
    //-------------------------------------------------------------------
    void Object::PackageControl()
    {
        //飛行中・移動中・配達中は操作できない
        if (flying || moving || delivering)
        {
            return;
        }

        //荷物を持っていない場合
        if (GetPackageCount() <= 0)
        {
            return;
        }

        //持っている荷物の配達先なら配達開始
        if (IsDeliveryPoint())
        {
            StartDelivery();
        }
        //配達先ではない場合は荷物を置く
        else
        {
            DropPackage();
        }
    }

    //-------------------------------------------------------------------
    //荷物取得
    //-------------------------------------------------------------------
    void Object::PickupPackage()
    {
        //飛行中は荷物を取得できない
        if (flying)
        {
            return;
        }

        //最大数まで持っている場合
        if (GetPackageCount() >= GetMaxPackage())
        {
            return;
        }

        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName, Item::defName);

        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (item == nullptr || board == nullptr)
        {
            return;
        }

        for (int i = 0; i < Item::Object::MAX_ITEMS; i++)
        {
            auto& data = item->items[i];

            //使用されていないアイテム
            if (!data.active)
            {
                continue;
            }

            //荷物以外のアイテム
            if (data.type != Item::Item_Package)
            {
                continue;
            }

            float px = board->boardX + data.mapX * board->cellSize;
            float py = board->boardY + data.mapY * board->cellSize;

            float dx = px - posX;
            float dy = py - posY;

            //20ピクセル以内で取得
            if (dx * dx + dy * dy > 20.0f * 20.0f)
            {
                continue;
            }

            //1個目の荷物
            if (!hasPackage)
            {
                hasPackage = true;

                packageValue = data.value;
                packageNumber = data.number;

                packageDeliveryX = data.deliveryX;
                packageDeliveryY = data.deliveryY;

                packagePosX = posX;
                packagePosY = posY;

                for (int j = 0; j < FOLLOW_MAX; j++)
                {
                    followX[j] = posX;
                    followY[j] = posY;
                }
            }
            //2個目の荷物
            else if (IsHorseMode() && !hasPackage2)
            {
                hasPackage2 = true;

                packageValue2 = data.value;
                packageNumber2 = data.number;

                packageDeliveryX2 = data.deliveryX;
                packageDeliveryY2 = data.deliveryY;

                packagePosX2 = followX[FOLLOW_MAX - 1];
                packagePosY2 = followY[FOLLOW_MAX - 1];
            }
            else
            {
                return;
            }

            //マップ上の荷物を消す
            data.active = false;

            UpdateSpeed();

            return;
        }
    }

    //-------------------------------------------------------------------
    //荷物を置く
    //-------------------------------------------------------------------
    void Object::DropPackage()
    {
        //飛行中・移動中・配達中は置けない
        if (flying || moving || delivering)
        {
            return;
        }

        //荷物を持っていない場合
        if (GetPackageCount() <= 0)
        {
            return;
        }

        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName, Item::defName);

        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (item == nullptr || board == nullptr)
        {
            return;
        }

        //ワープ入口には荷物を置けない
        if (board->IsWarp(mapX, mapY))
        {
            return;
        }

        //現在のマスに荷物を置けるか
        if (!item->CanSpawn(mapX, mapY))
        {
            return;
        }

        for (int i = 0; i < Item::Object::MAX_ITEMS; i++)
        {
            auto& data = item->items[i];

            if (data.active)
            {
                continue;
            }

            data.type = Item::Item_Package;

            data.mapX = mapX;
            data.mapY = mapY;

            //2個持っている場合は後ろの荷物を置く
            if (hasPackage2)
            {
                data.value = packageValue2;
                data.number = packageNumber2;

                data.deliveryX = packageDeliveryX2;
                data.deliveryY = packageDeliveryY2;

                ClearPackage(1);
            }
            else
            {
                data.value = packageValue;
                data.number = packageNumber;

                data.deliveryX = packageDeliveryX;
                data.deliveryY = packageDeliveryY;

                ClearPackage(0);
            }

            data.active = true;

            //すぐに拾い直さないようにする
            dropLock = true;

            dropX = mapX;
            dropY = mapY;

            SortPackage();

            return;
        }
    }

    //-------------------------------------------------------------------
    //配達先か確認
    //-------------------------------------------------------------------
    bool Object::IsDeliveryPoint()
    {
        return HasDeliveryPoint(mapX, mapY);
    }

    //-------------------------------------------------------------------
    //配達開始
    //-------------------------------------------------------------------
    void Object::StartDelivery()
    {
        //飛行中・移動中・配達中は開始できない
        if (flying || moving || delivering)
        {
            return;
        }

        //1個目の荷物の配達先と一致
        if (hasPackage &&
            mapX == packageDeliveryX &&
            mapY == packageDeliveryY)
        {
            deliveringNumber = packageNumber;
        }
        //2個目の荷物の配達先と一致
        else if (hasPackage2 &&
            mapX == packageDeliveryX2 &&
            mapY == packageDeliveryY2)
        {
            deliveringNumber = packageNumber2;
        }
        else
        {
            return;
        }

        //配達開始
        delivering = true;
        deliveryTimer = 0;

        //荷物操作の予約を解除
        packageInput = false;

        //以前の移動方向をリセット
        inputX = 0;
        inputY = 0;

        moving = false;

        targetX = mapX;
        targetY = mapY;

        animCnt = 0;
        animFrame = 0;
    }

    //-------------------------------------------------------------------
    //配達時間の更新
    //-------------------------------------------------------------------
    void Object::UpdateDelivery()
    {
        //配達中以外は処理しない
        if (!delivering)
        {
            return;
        }

        //移動中・飛行中はキャンセル
        if (moving || flying)
        {
            CancelDelivery();
            return;
        }

        //配達対象の荷物がなくなった場合
        if (!HasPackageNumber(deliveringNumber))
        {
            CancelDelivery();
            return;
        }

        //配達対象の荷物と配達先を確認
        bool valid = false;

        if (hasPackage &&
            packageNumber == deliveringNumber &&
            mapX == packageDeliveryX &&
            mapY == packageDeliveryY)
        {
            valid = true;
        }

        if (hasPackage2 &&
            packageNumber2 == deliveringNumber &&
            mapX == packageDeliveryX2 &&
            mapY == packageDeliveryY2)
        {
            valid = true;
        }

        if (!valid)
        {
            CancelDelivery();
            return;
        }

        //配達時間を進める
        deliveryTimer++;

        //120フレームで配達完了
        if (deliveryTimer >= 120)
        {
            DeliveryPackage();
        }
    }

    //-------------------------------------------------------------------
    //配達キャンセル
    //-------------------------------------------------------------------
    void Object::CancelDelivery()
    {
        delivering = false;
        deliveryTimer = 0;
        deliveringNumber = 0;
    }

    //-------------------------------------------------------------------
    //荷物を配達する
    //-------------------------------------------------------------------
    void Object::DeliveryPackage()
    {
        //2秒経過していない場合は配達しない
        if (!delivering || deliveryTimer < 120)
        {
            return;
        }

        //飛行中・移動中は配達できない
        if (flying || moving)
        {
            CancelDelivery();
            return;
        }

        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName, Game::defName);

        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName, Item::defName);

        if (game == nullptr || item == nullptr)
        {
            CancelDelivery();
            return;
        }

        if (game->gameEnd)
        {
            CancelDelivery();
            return;
        }

        //1個目の荷物の配達先と一致
        if (hasPackage &&
            packageNumber == deliveringNumber &&
            mapX == packageDeliveryX &&
            mapY == packageDeliveryY)
        {
            //現在の荷物の価値を所持金に加算
            game->money += packageValue;

            //荷物を消す
            ClearPackage(0);

            //荷物の消滅数を増やす
            item->RemovePackage();

            //残りの荷物を整理
            SortPackage();

            //配達状態をリセット
            CancelDelivery();

            se::Play("money");

            return;
        }

        //2個目の荷物の配達先と一致
        if (hasPackage2 &&
            packageNumber2 == deliveringNumber &&
            mapX == packageDeliveryX2 &&
            mapY == packageDeliveryY2)
        {
            //現在の荷物の価値を所持金に加算
            game->money += packageValue2;

            //荷物を消す
            ClearPackage(1);

            //荷物の消滅数を増やす
            item->RemovePackage();

            //残りの荷物を整理
            SortPackage();

            //配達状態をリセット
            CancelDelivery();

            se::Play("money");

            return;
        }

        CancelDelivery();
    }

    //-------------------------------------------------------------------
    //荷物にダメージを与える
    //-------------------------------------------------------------------
    void Object::DamagePackage(bool powerUp)
    {
        //飛行中はダメージを受けない
        if (flying)
        {
            return;
        }

        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName, Item::defName);

        if (item == nullptr)
        {
            return;
        }

        //通常攻撃のダメージ
        int damage = 750;

        //攻撃力上昇中
        if (powerUp)
        {
            damage = 1000;
        }

        //1個目の荷物
        if (hasPackage)
        {
            packageValue -= damage;

            //価値が0になったら破壊
            if (packageValue <= 0)
            {
                //配達中の荷物が破壊された場合
                if (delivering && packageNumber == deliveringNumber)
                {
                    CancelDelivery();
                }

                ClearPackage(0);

                item->RemovePackage();
            }
        }

        //2個目の荷物
        if (hasPackage2)
        {
            packageValue2 -= damage;

            //価値が0になったら破壊
            if (packageValue2 <= 0)
            {
                //配達中の荷物が破壊された場合
                if (delivering && packageNumber2 == deliveringNumber)
                {
                    CancelDelivery();
                }

                ClearPackage(1);

                item->RemovePackage();
            }
        }

        SortPackage();
    }

    //-------------------------------------------------------------------
    //勇者から攻撃を受けたときの処理
    //-------------------------------------------------------------------
    void Object::TakeDamage(bool powerUp)
    {
        //飛行中・無敵時間中はダメージを受けない
        if (flying || IsInvincible())
        {
            return;
        }

        //ゲームタスクを取得
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName, Game::defName);

        if (game == nullptr)
        {
            return;
        }

        //ゲーム終了後は処理しない
        if (game->gameEnd)
        {
            return;
        }

        //荷物を持っている場合
        if (hasPackage || hasPackage2)
        {
            DamagePackage(powerUp);
        }
        //荷物を持っていない場合
        else
        {
            //治療費として借金を1000増やす
            game->AddDebt(1000);
        }

        //ダメージを受けた後は2秒間速度上昇
        damageSpeedTimer = 120;

        //ダメージを受けた後は2秒間無敵
        invincibleTimer = 120;

        //移動速度を更新
        UpdateSpeed();
    }

    //-------------------------------------------------------------------
    //荷物の追従処理
    //-------------------------------------------------------------------
    void Object::PackageFollow()
    {
        //プレイヤーが移動した場合
        if (followX[0] != posX || followY[0] != posY)
        {
            for (int i = FOLLOW_MAX - 1; i > 0; i--)
            {
                followX[i] = followX[i - 1];
                followY[i] = followY[i - 1];
            }

            followX[0] = posX;
            followY[0] = posY;
        }

        //1個目の荷物
        if (hasPackage)
        {
            packagePosX = followX[11];
            packagePosY = followY[11];
        }

        //2個目の荷物
        if (hasPackage2)
        {
            packagePosX2 = followX[23];
            packagePosY2 = followY[23];
        }
    }

    //-------------------------------------------------------------------
    //配達ゲージ描画
    //-------------------------------------------------------------------
    void Object::DeliveryGauge_Render()
    {
        //配達中のみ表示する
        if (!delivering)
        {
            return;
        }

        if (res == nullptr || res->deliveryGaugeImg == nullptr)
        {
            return;
        }

        //円形ゲージの中心座標
        float centerX = posX + 16.0f;
        float centerY = posY + 26.0f;

        //円形ゲージの半径
        float radius = 16.0f;

        //現在のゲージ量
        int gauge = deliveryTimer * 60 / 120;

        //円形ゲージを描画
        for (int i = 0; i < 60; i++)
        {
            //12時の位置から時計回り
            float angle = i * 2.0f * 3.14159265f / 60.0f
                - 3.14159265f / 2.0f;

            float x = centerX + std::cos(angle) * radius;
            float y = centerY + std::sin(angle) * radius;

            //ゲージ1個分の描画範囲
            ML::Box2D draw(x - 2.0f, y - 2.0f, 4.0f, 4.0f);

            //灰色のゲージ
            ML::Box2D src(0, 0, 8, 8);

            //配達が進んだ部分を黄緑色にする
            if (i < gauge)
            {
                src = ML::Box2D(8, 0, 8, 8);
            }

            res->deliveryGaugeImg->Draw(draw, src);
        }
    }

    //-------------------------------------------------------------------
    //描画処理
    //-------------------------------------------------------------------
    void Object::Render2D_AF()
    {
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName, Board::defName);

        if (board == nullptr || res == nullptr)
        {
            return;
        }

        //配達ゲージ描画
        DeliveryGauge_Render();

        //無敵時間中は6フレームごとに点滅
        if (IsInvincible())
        {
            if ((invincibleTimer / 6) % 2 == 0)
            {
                return;
            }
        }

        //描画する画像
        DG::Image::SP playerImg = res->img;

        //方向とアニメーション番号
        int dir = direction;
        int frame = animFrame;

        if (dir < 0 || dir > 3)
        {
            dir = 0;
        }

        if (frame < 0 || frame > 3)
        {
            frame = 0;
        }

        //徒歩画像の切り取り位置
        int srcX[4][4] =
        {
            {599, 851, 1111, 1369},
            {606, 868, 1128, 1385},
            {602, 859, 1123, 1384},
            {611, 869, 1129, 1389}
        };

        int srcY[4][4] =
        {
            {15, 15, 15, 16},
            {194, 194, 194, 196},
            {370, 370, 370, 372},
            {547, 547, 547, 547}
        };

        int srcW[4][4] =
        {
            {182, 184, 188, 182},
            {189, 188, 191, 184},
            {185, 187, 185, 187},
            {175, 175, 174, 178}
        };

        int srcH[4][4] =
        {
            {163, 163, 163, 162},
            {161, 161, 161, 160},
            {160, 160, 160, 158},
            {165, 165, 165, 165}
        };

        int margin = 3;

        ML::Box2D src(
            srcX[dir][frame] - margin,
            srcY[dir][frame] - margin,
            srcW[dir][frame] + margin * 2,
            srcH[dir][frame] + margin * 2
        );

        //描画サイズ
        float drawW = (float)board->cellSize;
        float drawH = (float)board->cellSize;

        //馬車モード
        if (IsHorseMode())
        {
            playerImg = res->horseImg;

            int horseX[4] = { 165, 475, 785, 1090 };
            int horseY[4] = { 0, 265, 500, 740 };
            int horseH[4] = { 265, 235, 240, 284 };

            src = ML::Box2D(
                horseX[frame],
                horseY[dir],
                280,
                horseH[dir]
            );

            drawW = 44.0f;
            drawH = drawW * horseH[dir] / 280.0f;
        }
        //ドラゴンモード
        else if (IsDoragonMode())
        {
            playerImg = res->dragonImg;

            //下・左・右・上
            int dragonY[4] = { 0, 355, 181, 543 };

            src = ML::Box2D(
                500 + frame * 290,
                dragonY[dir] - 5,
                290,
                181
            );

            drawW = 48.0f;
            drawH = 30.0f;
        }

        //画像が読み込まれていない場合
        if (playerImg == nullptr)
        {
            return;
        }

        //描画位置
        float drawX = posX + (board->cellSize - drawW) / 2.0f;
        float drawY = posY + board->cellSize - drawH;

        //飛行中は表示位置を上げる
        if (flying)
        {
            drawY -= 12.0f;
        }

        ML::Box2D draw(drawX, drawY, drawW, drawH);

        //画像を描画する
        playerImg->Draw(draw, src);
    }

    //-------------------------------------------------------------------
    //終了処理
    //-------------------------------------------------------------------
    bool Object::Finalize()
    {
        //風のエフェクトを終了する
        Wind_End();

        this->res.reset();

        return true;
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
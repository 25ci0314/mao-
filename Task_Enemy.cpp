#include "MyPG.h"
#include "Task_Enemy.h"
#include "Task_Board.h"
#include "Task_Game.h"
#include "Task_Item.h"
#include "sound.h"
#include "Task_StartTimer.h"

namespace Enemy
{
    Resource::WP Resource::instance;

    // ==============================
    // リソースのコンストラクタ
    // ==============================
    Resource::Resource()
    {
    }

    // ==============================
    // リソースのデストラクタ
    // ==============================
    Resource::~Resource()
    {
        Finalize();
    }

    // ==============================
    // リソースの作成
    // ==============================
    Resource::SP Resource::Create()
    {
        Resource::SP sp = instance.lock();

        if (sp == nullptr)
        {
            sp = Resource::SP(new Resource());

            if (sp->Initialize() == false)
            {
                return nullptr;
            }

            instance = sp;
        }

        return sp;
    }

    // ==============================
    // 画像の読み込み
    // ==============================
    bool Resource::Initialize()
    {
        // 勇者の歩行画像を読み込む
        img = DG::Image::Create("./data/image/Hero.png");

        // 勇者の攻撃画像を読み込む
        imgAttack = DG::Image::Create("./data/image/Hero_Attack.png");

        //SE
        se::LoadFile("attack", "./data/sound/se/剣で斬る (1).wav");
        se::SetVolume("attack", 100);

        // 歩行画像が読み込めなかった場合
        if (img == nullptr)
        {
            return false;
        }

        // 攻撃画像が読み込めなかった場合
        if (imgAttack == nullptr)
        {
            return false;
        }

        return true;
    }

    // ==============================
    // 画像の解放
    // ==============================
    bool Resource::Finalize()
    {
        img.reset();
        imgAttack.reset();

        return true;
    }

    // ==============================
    // 勇者のコンストラクタ
    // ==============================
    Object::Object()
    {
    }

    // ==============================
    // 勇者のデストラクタ
    // ==============================
    Object::~Object()
    {
        B_Finalize();
    }

    // ==============================
    // 勇者の作成
    // ==============================
    Object::SP Object::Create(bool flagGameEnginePushBack_)
    {
        Object::SP ob = Object::SP(new Object());

        ob->me = ob;

        if (flagGameEnginePushBack_)
        {
            ge->PushBack(ob);
        }

        if (ob->B_Initialize() == false)
        {
            ob->Kill();

            return nullptr;
        }

        return ob;
    }

    // ==============================
    // 初期化処理の呼び出し
    // ==============================
    bool Object::B_Initialize()
    {
        return Initialize();
    }

    // ==============================
    // 終了処理の呼び出し
    // ==============================
    bool Object::B_Finalize()
    {
        return Finalize();
    }

    // ==============================
    // 勇者の初期化
    // ==============================
    bool Object::Initialize()
    {
        // 勇者のタスクを初期化する
        if (BTask::Initialize(defGroupName, defName, true) == false)
        {
            return false;
        }

        // 勇者が使用する画像を取得する
        res = Resource::Create();

        if (res == nullptr)
        {
            return false;
        }

        //描画優先順位
        this->render2D_Priority[1] = .9f;

        // 勇者の初期位置
        SetPosition(10, 5);

        // 勇者の移動速度
        SetMoveSpeed(2.0f);

        // 最初は下を向く
        direction = Direction::Down;

        // 最初の攻撃方向も下にする
        attackDirection = Direction::Down;

        // 攻撃にかかる時間
        attackTime = 18;

        // 攻撃後に動けなくなる時間
        recoveryTime = 60;

        // 次の攻撃までの時間
        coolTime = 30;

        // 最初は通常の移動状態にする
        ChangeActionState(ActionState::Move, 0);

        // 攻撃が当たったかどうか
        attackHit = false;

        // 攻撃の先行入力の初期化
        attackInput = false;
        attackInputDirection = Direction::Down;

        // 歩行アニメーションの初期化
        walkAnimCnt = 0;
        walkFrame = 0;

        // 移動とアニメーションのカウント
        moveCnt = 0;
        animCnt = 0;

        // 最初は待機モーション
        UpdateMotion(Motion::Idle);

        this->gameStarted = false;

        // AIで勇者を操作する
        // Game側で対戦モードに合わせて変更する
        aiControl = true;

        // オーラエフェクトの初期化
        speedEffect = nullptr;
        powerEffect = nullptr;

        return true;
    }

    // ==============================
    // 勇者の更新処理
    // ==============================
    void Object::UpDate()
    {
        // ゲームタスクを取得
        auto game = ge->GetTask<Game::Object>(
            Game::defGroupName,
            Game::defName
        );

        // ゲームが終了している場合
        if (game != nullptr)
        {
            if (game->gameEnd)
            {
                attackInput = false;

                return;
            }
        }

        //スタートタイマー取得
        auto st = ge->GetTask<StartTimer::Object>(
            StartTimer::defGroupName,
            StartTimer::defName
        );

        if (st == nullptr) {
            this->gameStarted = true;
        }

        if (this->gameStarted) {
            // 攻撃状態や硬直時間を更新する
            UpdateActionState();

            // ==============================
            // 移動速度の更新
            // ==============================
            Speed_Update();

            // ==============================
            // アイテムの取得
            // ==============================
            Item_Update();

            // ==============================
            // 二人対戦の場合
            // ==============================
            if (aiControl == false)
            {
                PlayerControl();
            }

            // 移動していたかを保存する
            bool wasMoving = moving;

            // 沼地を移動しているかを保存する
            bool onMud = IsMovingOnMud();

            // 移動できる状態なら移動する
            if (CanMove())
            {
                Move();
            }

            // ==============================
            // 移動後の攻撃入力
            // ==============================
            if (aiControl == false)
            {
                // 次のマスに到着したら予約した攻撃を行う
                AttackInput_Update();
            }

            // 移動後のアイテム取得
            Item_Update();

            // ==============================
            // 歩行アニメーションの更新
            // ==============================
            if (wasMoving)
            {
                // 移動している間はカウントを増やす
                walkAnimCnt++;

                // 通常時は4フレームごとに切り替える
                int animSpeed = 4;

                // 沼地では歩行アニメーションも遅くする
                if (onMud)
                {
                    animSpeed = 8;
                }

                if (walkAnimCnt >= animSpeed)
                {
                    walkAnimCnt = 0;

                    walkFrame++;

                    // 歩行画像は横に4コマある
                    if (walkFrame >= 4)
                    {
                        walkFrame = 0;
                    }
                }
            }
            else
            {
                // 止まっているときは最初の画像に戻す
                walkAnimCnt = 0;
                walkFrame = 0;
            }

            // ==============================
            // 勇者のモーションを決める
            // ==============================

            // 攻撃している場合
            if (actionState == ActionState::Attack)
            {
                UpdateMotion(Motion::Attack);
            }
            // 移動している場合
            else if (moving)
            {
                UpdateMotion(Motion::Walk);
            }
            // 何もしていない場合
            else
            {
                UpdateMotion(Motion::Idle);
            }
            // ==============================
            // オーラエフェクトの更新
            // ==============================
            Aura_Update();
        }
    }

    // ==============================
    // 2Pプレイヤーの操作
    // ==============================
    void Object::PlayerControl()
    {
        // 2Pコントローラーの入力を取得
        auto inp = ge->in2->GetState();

        // マップタスクを取得
        auto board = ge->GetTask<Board::Object>(
            Board::defGroupName,
            Board::defName
        );

        // アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        if (board == nullptr)
        {
            return;
        }

        // ==============================
        // アイテム使用
        // ==============================
        if (inp.B2.down)
        {
            if (!moving && CanMove())
            {
                if (item != nullptr)
                {
                    item->UseHeroItem(mapX, mapY);
                }
            }
        }

        // 攻撃中や硬直中の場合
        if (CanMove() == false)
        {
            attackInput = false;

            return;
        }

        // ==============================
        // 移動方向を決める
        // ==============================
        int dx = 0;
        int dy = 0;

        // 入力された方向
        Direction inputDirection = direction;

        // 左方向
        if (inp.LStick.BL.on)
        {
            inputDirection = Direction::Left;
            dx = -1;
        }

        // 右方向
        else if (inp.LStick.BR.on)
        {
            inputDirection = Direction::Right;
            dx = 1;
        }

        // 上方向
        else if (inp.LStick.BU.on)
        {
            inputDirection = Direction::Up;
            dy = -1;
        }

        // 下方向
        else if (inp.LStick.BD.on)
        {
            inputDirection = Direction::Down;
            dy = 1;
        }

        // ==============================
        // 攻撃の先行入力
        // ==============================

        // 移動中でも攻撃入力を受け付ける
        if (inp.B1.down)
        {
            attackInput = true;

            // ボタンを押したときの方向を保存する
            attackInputDirection = inputDirection;
        }

        // 移動中の場合は到着するまで待つ
        if (moving)
        {
            return;
        }

        // ==============================
        // 攻撃
        // ==============================
        if (attackInput)
        {
            AttackInput_Update();

            // 攻撃を優先するため移動処理は行わない
            return;
        }

        // 停止中は入力方向に向きを変える
        direction = inputDirection;

        // ==============================
        // 移動
        // ==============================

        // 移動入力がない場合
        if (dx == 0 && dy == 0)
        {
            return;
        }

        // 移動先が壁の場合
        if (board->IsWall(mapX + dx, mapY + dy))
        {
            return;
        }

        // 移動方向を設定
        SetMoveDirection(dx, dy);
    }

    // ==============================
    // 攻撃の先行入力を実行する
    // ==============================
    void Object::AttackInput_Update()
    {
        // 攻撃入力が予約されていない場合
        if (!attackInput)
        {
            return;
        }

        // 攻撃中や硬直中の場合
        if (!CanAttack())
        {
            attackInput = false;

            return;
        }

        // 移動中は次のマスに到着するまで待つ
        if (moving)
        {
            return;
        }

        // 攻撃できるか確認する
        if (!IsAttackReady())
        {
            return;
        }

        // 保存していた攻撃方向に向く
        direction = attackInputDirection;

        // 攻撃入力の予約を解除する
        attackInput = false;

        // 攻撃開始
        StartEnemyAttack();
    }

    // ==============================
    // アイテムの取得
    // ==============================
    void Object::Item_Update()
    {
        // アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        if (item == nullptr)
        {
            return;
        }

        // マスの途中では取得しない
        if (moving)
        {
            return;
        }

        // 勇者の現在位置にあるアイテムを取得
        item->PickupHeroItem(mapX, mapY);
    }

    // ==============================
    // 移動速度の更新
    // ==============================
    void Object::Speed_Update()
    {
        // アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        // アイテムタスクがない場合
        if (item == nullptr)
        {
            SetMoveSpeed(2.0f);

            return;
        }

        // 速度上昇アイテムを使用中
        if (item->IsSpeedUp())
        {
            SetMoveSpeed(6.0f);
        }

        // 通常時
        else
        {
            SetMoveSpeed(3.0f);
        }

        // 沼地による速度の減少はBChara側で行う
    }
    // ==============================
    // オーラエフェクトの更新
    // ==============================
    void Object::Aura_Update()
    {
        // アイテムタスクを取得
        auto item = ge->GetTask<Item::Object>(
            Item::defGroupName,
            Item::defName
        );

        // アイテムタスクがない場合
        if (item == nullptr)
        {
            Aura_End();

            return;
        }

        // 勇者の中央座標
        float effectX = posX + 16.0f;
        float effectY = posY + 10.0f;

        // ==============================
        // スピードアップの青い気
        // ==============================
        if (item->IsSpeedUp())
        {
            // エフェクトが存在しない場合だけ生成する
            if (speedEffect == nullptr)
            {
                speedEffect = ge->CreateEffect(
                    10,
                    ML::Vec2(effectX, effectY)
                );
            }

            // 勇者の現在位置に追従させる
            if (speedEffect != nullptr)
            {
                speedEffect->pos.x = effectX;
                speedEffect->pos.y = effectY;
            }
        }
        else
        {
            // スピードアップが終了した場合
            if (speedEffect != nullptr)
            {
                speedEffect->Kill();
                speedEffect.reset();
            }
        }

        // ==============================
        // 攻撃力アップの赤い気
        // ==============================
        if (item->IsPowerUp())
        {
            // エフェクトが存在しない場合だけ生成する
            if (powerEffect == nullptr)
            {
                powerEffect = ge->CreateEffect(
                    11,
                    ML::Vec2(effectX, effectY)
                );
            }

            // 勇者の現在位置に追従させる
            if (powerEffect != nullptr)
            {
                powerEffect->pos.x = effectX;
                powerEffect->pos.y = effectY;
            }
        }
        else
        {
            // 攻撃力アップが終了した場合
            if (powerEffect != nullptr)
            {
                powerEffect->Kill();
                powerEffect.reset();
            }
        }
    }

    // ==============================
    // オーラエフェクトの終了
    // ==============================
    void Object::Aura_End()
    {
        // 青い気を消滅させる
        if (speedEffect != nullptr)
        {
            speedEffect->Kill();
            speedEffect.reset();
        }

        // 赤い気を消滅させる
        if (powerEffect != nullptr)
        {
            powerEffect->Kill();
            powerEffect.reset();
        }
    }
    // ==============================
    // 勇者の描画処理
    // ==============================
    void Object::Render2D_AF()
    {
        // 画像が存在しない場合
        if (res == nullptr)
        {
            return;
        }

        // 画像の何行目を使用するか
        int dir = 0;

        // 下向きは1行目
        if (direction == Direction::Down)
        {
            dir = 0;
        }
        // 左向きは2行目
        else if (direction == Direction::Left)
        {
            dir = 1;
        }
        // 右向きは3行目
        else if (direction == Direction::Right)
        {
            dir = 2;
        }
        // 上向きは4行目
        else if (direction == Direction::Up)
        {
            dir = 3;
        }

        // ==============================
        // 攻撃中の描画
        // ==============================
        if (actionState == ActionState::Attack)
        {
            // 攻撃中は向きを変更しない
            if (attackDirection == Direction::Down)
            {
                dir = 0;
            }
            else if (attackDirection == Direction::Left)
            {
                dir = 1;
            }
            else if (attackDirection == Direction::Right)
            {
                dir = 2;
            }
            else if (attackDirection == Direction::Up)
            {
                dir = 3;
            }

            // 攻撃開始から何フレーム経過したか
            int elapsed = attackTime - actionTimer;

            // 攻撃画像の何コマ目を表示するか
            int frame = 0;

            // 攻撃時間を4コマに分ける
            if (attackTime > 0)
            {
                frame = elapsed * 4 / attackTime;
            }

            // 画像の範囲外にならないようにする
            if (frame < 0)
            {
                frame = 0;
            }

            if (frame > 3)
            {
                frame = 3;
            }

            // ==============================
            // 攻撃画像の切り取り位置
            // ==============================

            // 攻撃画像全体は640×680ピクセル
            // 横4コマ、縦4コマ
            // 斬撃が見切れないように個別に指定する

            // X座標、Y座標、横幅、縦幅
            ML::Box2D attackSrc[4][4] =
            {
                // ==========================
                // 下向きの攻撃
                // ==========================
                {
                    ML::Box2D(0,   0, 150, 165),
                    ML::Box2D(150, 0, 155, 165),
                    ML::Box2D(305, 0, 160, 165),
                    ML::Box2D(465, 0, 155, 165)
                },

                // ==========================
                // 左向きの攻撃
                // ==========================
                {
                    ML::Box2D(0,   165, 150, 165),
                    ML::Box2D(150, 165, 145, 165),
                    ML::Box2D(280, 165, 180, 165),
                    ML::Box2D(465, 165, 155, 165)
                },

                // ==========================
                // 右向きの攻撃
                // ==========================
                {
                    ML::Box2D(0,   340, 145, 130),
                    ML::Box2D(145, 340, 150, 130),
                    ML::Box2D(295, 340, 185, 130),
                    ML::Box2D(480, 340, 140, 130)
                },

                // ==========================
                // 上向きの攻撃
                // ==========================
                {
                    ML::Box2D(0,   490, 150, 170),
                    ML::Box2D(150, 490, 155, 170),
                    ML::Box2D(305, 470, 160, 190),
                    ML::Box2D(465, 490, 155, 170)
                }
            };

            // 方向とアニメーション番号から
            // 切り取り範囲を取得する
            ML::Box2D src = attackSrc[dir][frame];

            // ==============================
            // 攻撃中の表示サイズ
            // ==============================

            // 通常時と同じ32×32で表示する
            float attackSize = 32.0f;

            // 通常時の中央に合わせる
            float offset = (32.0f - attackSize) / 2.0f;

            // 攻撃中の表示位置と大きさ
            ML::Box2D attackDraw(
                posX + offset,
                posY + offset,
                attackSize,
                attackSize
            );

            // 攻撃画像を描画する
            res->imgAttack->Draw(
                attackDraw,
                src
            );
        }

        // ==============================
        // 通常時の描画
        // ==============================
        else
        {
            // 止まっているときは0コマ目
            int frame = 0;

            // 移動している場合は歩行アニメーション
            if (moving)
            {
                frame = walkFrame;
            }

            // ==============================
            // 歩行画像の切り取り位置
            // ==============================

            // 歩行画像全体は640×680ピクセル
            // 横4コマ、縦4コマ
            // 1コマは160×170ピクセル

            ML::Box2D src(
                frame * 160,
                dir * 170,
                160,
                170
            );

            // 通常時の表示サイズは32×32
            ML::Box2D draw(
                posX,
                posY,
                32,
                32
            );

            // 歩行画像を描画する
            res->img->Draw(
                draw,
                src
            );
        }
    }

    // ==============================
    // 勇者の攻撃開始
    // ==============================
    void Object::StartEnemyAttack()
    {
        // 攻撃できない状態なら何もしない
        if (IsAttackReady() == false)
        {
            return;
        }

        // 攻撃開始時の方向を保存する
        attackDirection = direction;

        // 新しい攻撃なので当たり判定を戻す
        attackHit = false;

        // 攻撃入力の予約を解除する
        attackInput = false;

        // 攻撃アニメーションを開始する
        StartAttack(attackTime);
    }

    // ==============================
    // プレイヤーへの攻撃判定
    // ==============================
    bool Object::CheckAttackHit(
        float playerX,
        float playerY,
        bool playerFlying
    )
    {
        // 攻撃中でなければ当たらない
        if (IsAttacking() == false)
        {
            return false;
        }

        // プレイヤーが飛行中なら攻撃は当たらない
        if (playerFlying)
        {
            return false;
        }

        // 同じ攻撃で一度当たっていたら判定しない
        if (attackHit)
        {
            return false;
        }

        // 攻撃開始から何フレーム経過したか
        int attackFrame = attackTime - actionTimer;

        // 攻撃開始3フレーム目から当たる
        if (attackFrame < 3)
        {
            return false;
        }

        // 攻撃開始15フレーム目まで当たる
        if (attackFrame > 15)
        {
            return false;
        }

        // 勇者から見たプレイヤーの位置
        float dx = playerX - posX;
        float dy = playerY - posY;

        // 攻撃が当たったかどうか
        bool hit = false;

        // ==============================
        // 下向きの攻撃判定
        // ==============================
        if (attackDirection == Direction::Down)
        {
            // 勇者より下側48ピクセル以内
            if (dy >= 0.0f && dy <= 48.0f)
            {
                // 左右32ピクセル以内
                if (dx >= -32.0f && dx <= 32.0f)
                {
                    hit = true;
                }
            }
        }

        // ==============================
        // 上向きの攻撃判定
        // ==============================
        else if (attackDirection == Direction::Up)
        {
            // 勇者より上側48ピクセル以内
            if (dy <= 0.0f && dy >= -48.0f)
            {
                // 左右32ピクセル以内
                if (dx >= -32.0f && dx <= 32.0f)
                {
                    hit = true;
                }
            }
        }

        // ==============================
        // 左向きの攻撃判定
        // ==============================
        else if (attackDirection == Direction::Left)
        {
            // 勇者より左側48ピクセル以内
            if (dx <= 0.0f && dx >= -48.0f)
            {
                // 上下32ピクセル以内
                if (dy >= -32.0f && dy <= 32.0f)
                {
                    hit = true;
                }
            }
        }

        // ==============================
        // 右向きの攻撃判定
        // ==============================
        else if (attackDirection == Direction::Right)
        {
            // 勇者より右側48ピクセル以内
            if (dx >= 0.0f && dx <= 48.0f)
            {
                // 上下32ピクセル以内
                if (dy >= -32.0f && dy <= 32.0f)
                {
                    hit = true;
                }
            }
        }

        // 攻撃が当たった場合
        if (hit)
        {
            //SE　剣を切る音
            se::Play("attack");

            // 同じ攻撃で再び当たらないようにする
            attackHit = true;
            
            return true;
        }

        // 攻撃が当たらなかった場合
        return false;
    }

    // ==============================
    // 攻撃できるか調べる
    // ==============================
    bool Object::IsAttackReady()
    {
        // 移動中は攻撃しない
        if (moving)
        {
            return false;
        }

        // 攻撃可能な状態か調べる
        return CanAttack();
    }

    // ==============================
    // 攻撃中か調べる
    // ==============================
    bool Object::IsAttacking()
    {
        return actionState == ActionState::Attack;
    }

    // ==============================
    // 攻撃後の硬直中か調べる
    // ==============================
    bool Object::IsRecovering()
    {
        return actionState == ActionState::Recovery;
    }

    // ==============================
    // AI操作の設定
    // ==============================
    void Object::SetAIControl(bool flag)
    {
        aiControl = flag;

        // 操作切り替え時に攻撃予約を解除する
        attackInput = false;
    }

    // ==============================
    // 勇者の終了処理
    // ==============================
    bool Object::Finalize()
    {
        // 使用していた画像リソースを解放する
        res.reset();

        return true;
    }
}
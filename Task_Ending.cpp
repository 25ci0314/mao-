//-------------------------------------------------------------------
//エンディング
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "Task_Ending.h"
#include  "Task_Title.h"
#include  "Task_Game.h"
#include  "Task_UI.h"
#include "randomLib.h"
#include "sound.h"
#include"BChara.h"

namespace  Ending
{
	Resource::WP  Resource::instance;
	ML::Point  mpos;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		//画像
		this->imgBG = DG::Image::Create("./data/image/魔王城新築01.png");
		this->imgMaoju = DG::Image::Create("./data/image/魔王城04.png");
		this->imgSatu = DG::Image::Create("./data/image/札雨02.png");
		this->imgRotou = DG::Image::Create("./data/image/路頭ロゴ.png");
		this->imgE = DG::Image::Create("./data/image/spacekey.png");
		this->imgAme = DG::Image::Create("./data/image/ame02.png");
		this->imgHensai = DG::Image::Create("./data/image/返済ロゴ.png");
		this->imgNZ = DG::Image::Create("./data/image/残り時間.png");
		this->imgNH = DG::Image::Create("./data/image/残り返済額.png");
		this->img = DG::Image::Create("./data/image/数字列.png");
		this->TestFont =
			DG::Font::Create("HG丸ｺﾞｼｯｸM-PRO", 30, 50);
		
		//サウンドエフェクト
		se::LoadFile("push", "./data/sound/se/将棋・駒を指す03改良版.wav");
		se::SetVolume("push", 100);
		se::LoadFile("ame", "./data/sound/se/雨が降る1.wav");
		se::SetVolume("ame", 100);
		se::LoadFile("kami", "./data/sound/se/落雷4.wav");
		se::SetVolume("kami", 100);

		//BGM 
		bgm::LoadFile("ending_bgm", "./data/sound/bgm/Ebgm01.mp3");
		bgm::VolumeControl("ending_bgm", 90);
		bgm::LoadFile("ending_bgm2", "./data/sound/bgm/運命02.mp3");
		bgm::VolumeControl("ending_bgm2", 95);

		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->img.reset();
		this->imgHensai.reset();
		this->imgMaoju.reset();
		this->imgBG.reset();
		this->imgE.reset();
		this->imgRotou.reset();
		this->imgSatu.reset();
		this->imgAme.reset();
		this->imgUI.reset();
		this->imgNZ.reset();
		this->imgNH.reset();
		return true;
	}
	//-------------------------------------------------------------------
	//「初期化」タスク生成時に１回だけ行う処理
	bool  Object::Initialize()
	{
		//スーパークラス初期化
		__super::Initialize(defGroupName, defName, true);
		//リソースクラス生成orリソース共有
		this->res = Resource::Create();
		//シャイニングスター
		if (BChara::winner == 0) {
			bgm::Play("ending_bgm");
		}
		//運命
		if (BChara::winner == 1) {
			bgm::Play("ending_bgm2");
		}
		//★データ初期化
		this->logoPosY = 270;
		this->boardX = 336;
		this->boardY = 40;
		this->lPosX = 1280 / 6;
		this->lPosY = 720 / 8;
		this->hitBase = ML::Box2D(-60, -45, 120, 90);
		PosX = 640;
		PosY = 610;
		this->times = 0;
		this->timecnt = 0;
		this->logPX = 0;
		this->Spy = 0;
		this->Tcnt = 0;
		this->ET = 0;

		//★タスクの生成
		srand((unsigned)time(NULL));
		return  true;

	
	}
	//-------------------------------------------------------------------
	//「終了」タスク消滅時に１回だけ行う処理
	bool  Object::Finalize()
	{
		bgm::Stop("ending_bgm");
		bgm::Stop("ending_bgm2");
		se::Stop("ame");
		se::Stop("kami");
		//★データ＆タスク解放


		if (!ge->QuitFlag() && this->nextTaskCreate) {
			//★引き継ぎタスクの生成
			auto  nextTask = Title::Object::Create(true);
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
		auto inp = ge->in1->GetState();
		auto ms = ge->mouse->GetState();
		this->ET++;
		mpos.x = ms.pos.x;
		mpos.y = ms.pos.y;
		//マウスと駒UIの判定処理
		if (ms.LB.down) {
			ML::Box2D hit = hitBase;
			hit.x += PosX;
			hit.y += PosY - 40;
			hit.h += 90;
			if (hit.x <= mpos.x && mpos.x < hit.x + hit.w &&
				hit.y <= mpos.y && mpos.y < hit.y + hit.h) {
				se::Play("push");
				ge->StartCounter("test", 45); //フェードは90フレームなので半分の45で切り替え
				ge->CreateEffect(98, ML::Vec2(0, 0));
			}
		}
		if (Tcnt == 31) {
			se::Play("push");
		}
		
		if (inp.S1.down) {
			ge->StartCounter("test", 45); //フェードは90フレームなので半分の45で切り替え
			ge->CreateEffect(98, ML::Vec2(0, 0));
		}

		if (ge->getCounterFlag("test") == ge->LIMIT || this->ET > 94 * 60) {
			this->Kill();
		}

		if (logPY >= 720 * 3) {
			this->logPY = 1440;
		}

		if (Spy >= 720 * 3) {
			this->Spy = 1440;
		}

		if (logPX <= -1280) {
			this->logPX = 0;
		}

		if (Tcnt > 120) {
			this->logPY = logPY + 10;
			this->logPX = logPX - 2;
			this->Spy = Spy + 10;
		}

		/* auto inp = ge->in1->GetState();
	   if (inp.S1.down) {
		   this->time = 0;
	   }*/

		this->Tcnt++;
		this->timecnt++;
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		//ゲームを取得
		auto game = ge->GetTask<Game::Object>(
			Game::defGroupName,
			Game::defName
		);

		this->times = game->resultTime;
		this->s = game->resultRemainingDebt;

		//返済成功
		if (BChara::winner == 0){
			//背景
			{
				auto dbg = ML::Box2D(0, 0, 1280, 720);
				auto sbg = ML::Box2D(0, 0, 1920, 1080);
				this->res->imgBG->Draw(dbg, sbg);
			}
			//札雨
			{
				if (Tcnt > 120) {
					for (int i = -3; i < 0; i++) {
						ML::Box2D draw(0, Spy + 720 * i, 1280, 720);
						ML::Box2D src(0, 0, 1920, 1080);
						this->res->imgSatu->Draw(draw, src);
					}
				}
			}
			//借金返済ロゴ
			{
				if (Tcnt > 30) {
					ML::Box2D draw(this->lPosX, this->lPosY - 30, 868, 188);
					ML::Box2D src(0, 0, 2023, 777);
					this->res->imgHensai->Draw(draw, src);
				}
			}


			
		}

		//失敗時
		if (BChara::winner == 1) {
			//背景
			{
				ML::Box2D draw(0, 0, 1280, 720);
				ML::Box2D src(0, 0, 1280, 720);
				this->res->imgMaoju->Draw(draw, src);
			}
			//雨
			{
				if (Tcnt > 120) {
					for (int j = -1; j < 2; j++) {
						for (int i = -3; i < 0; i++) {
							ML::Box2D draw(logPX + 1280 * j, logPY + 720 * i, 1280, 720);
							ML::Box2D src(0, 0, 1920, 1080);
							this->res->imgAme->Draw(draw, src);
						}
					}
				}
				if (Tcnt == 180) {
					se::Play("ame");
				}

			}
			//雷
			{
				if (Tcnt % 211 ==210 ) {
					ML::Vec2 pos;
					pos.x = GetRandom((float)0.f, (float)ge->screen2DWidth);
					pos.y = 0;
					ge->CreateEffect(9, pos);
					se::Play("kami");
				}
			}
			//路頭に迷うロゴ
			{
				if (Tcnt > 30) {
					ML::Box2D draw(this->lPosX + 50, 50, 2172 / 3, 724 / 3);
					ML::Box2D src(0, 0, 2172, 724);
					this->res->imgRotou->Draw(draw, src);
				}
			}
			//残り返済額
			if (Tcnt > 75) {
				ML::Box2D draw(1080 / 5, 720 / 2 + (724 / 8), 2172 / 8, 724 / 8);
				ML::Box2D src(0, 0, 2172, 724);
				this->res->imgNH->Draw(draw, src);
			}
			//残りの返済額の表示
			if (Tcnt > 75) {
				char scoreTxt[9];
				sprintf(scoreTxt, "%05d", this->s);
				for (int i = 0; i < 5; i++) {

					int y = 217;
					int w = 214.5;
					int x = i * w * 0.3;
					int h = 250;
					auto draw = ML::Box2D(x + 600, 440, w * 0.3, h * 0.3);
					auto src = ML::Box2D((scoreTxt[i] - '0') * w, y, w, h);
					this->res->img->Draw(draw, src);

				}
			}
		}

		//残り時間
		if (Tcnt > 75) {
			ML::Box2D draw(1080 / 5, 720/2-30, 2172 / 8, 724 / 8);
			ML::Box2D src(0, 0, 2172, 724);
			this->res->imgNZ->Draw(draw, src);
		}

		if (Tcnt > 120) {
			//タイトルに戻るロゴ
			if (this->timecnt % 80 > 40) {
				ML::Box2D draw(1280 / 4 + 40, 720 / 8 * 5.8f, 2172 / 4, 724 / 4);
				ML::Box2D src(0, 0, 2172, 724);
				this->res->imgE->Draw(draw, src);

			}
		}

		//残り時間の表示
		if (Tcnt > 75) {
			char scoreTxt[9];
			sprintf(scoreTxt, "%03d", this->times);
			for (int i = 0; i < 3; i++) {

				int y = 217;
				int w = 214.5;
				int x = i * w * 0.3;
				int h = 250;
				auto draw = ML::Box2D(x + 600 + w * 0.3 * 2 , 330, w * 0.3, h * 0.3);
				auto src = ML::Box2D((scoreTxt[i] - '0') * w, y, w, h);
				this->res->img->Draw(draw, src);

			}
		}

			/*ML::Box2D textBox2(600, 350, 600 * 2, 600 * 2);
			string  text2 = to_string(this->times);
			res->TestFont->Draw(textBox2, text2, ML::Color(1, 1, 1, 1));*/

	}
	
	//★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
	//以下は基本的に変更不要なメソッド
	//★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
	//-------------------------------------------------------------------
	//タスク生成窓口
	Object::SP  Object::Create(bool  flagGameEnginePushBack_)
	{
		Object::SP  ob = Object::SP(new  Object());
		if (ob) {
			ob->me = ob;
			if (flagGameEnginePushBack_) {
				ge->PushBack(ob);//ゲームエンジンに登録
			}
			if (!ob->B_Initialize()) {
				ob->Kill();//イニシャライズに失敗したらKill
			}
			return  ob;
		}
		return nullptr;
	}
	//-------------------------------------------------------------------
	bool  Object::B_Initialize()
	{
		return  this->Initialize();
	}
	//-------------------------------------------------------------------
	Object::~Object() { this->B_Finalize(); }
	bool  Object::B_Finalize()
	{
		auto  rtv = this->Finalize();
		return  rtv;
	}
	//-------------------------------------------------------------------
	Object::Object() {	}
	//-------------------------------------------------------------------
	//リソースクラスの生成
	Resource::SP  Resource::Create()
	{
		if (auto sp = instance.lock()) {
			return sp;
		}
		else {
			sp = Resource::SP(new  Resource());
			if (sp) {
				sp->Initialize();
				instance = sp;
			}
			return sp;
		}
	}
	//-------------------------------------------------------------------
	Resource::Resource() {}
	//-------------------------------------------------------------------
	Resource::~Resource() { this->Finalize(); }
}
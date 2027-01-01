# ReviDelay HS ― ハース効果ディレイ

JUCE 8 で作った、ハース効果（先行音効果）を利用して音に左右の広がりを与えるエフェクトプラグインです。

## このプラグインについて

- **名前**: ReviDelay HS（旧名 Simple Haas、メーカー名: keiso、プラグインコード: Haas）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル／ステレオ両対応。モノラル入力は同じ信号を左右に出し、片側だけを遅らせてステレオ化します
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## ハース効果の原理

片チャンネルだけを 5〜35ms 程度遅らせると、脳は先に届いた方を音源の位置、遅れた方を反射や広がりとして知覚します（ハース効果／先行音効果）。音量を上げなくても左右の広がりが出るのが特徴です。

| 遅延 | 聞こえ方 |
|---|---|
| 0〜1 ms | フランジャー寄りの干渉 |
| 5〜20 ms | 自然な広がり（おすすめ範囲） |
| 20〜35 ms | 広いが、やや不自然さ・ダブつきが出始める |
| 40 ms〜 | ディレイ（エコー）として聞こえる |

## ⚠️ モノラル互換性の注意（コムフィルタ）

このプラグインをかけた音を **モノラルにまとめると、遅延した音と元の音が干渉して、特定の周波数が周期的に弱くなります（櫛形フィルタ／コムフィルタ現象）**。音が痩せたり、位相感がおかしく聞こえる場合があります。これはハース効果の原理上の副作用で、故障ではありません。

- スマホのスピーカーやクラブ等、モノラルで再生される環境向けの音源では特に注意してください。
- 画面の **Mono Check** ボタンを ON にすると出力をモノラル化（(L+R)/2 を左右両方へ出力）して試聴できます。広がりの設定を決めたら、最後に必ず Mono Check で痩せが許容範囲か確認するのがおすすめです。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| ON/OFF | ON / OFF | ON | OFF のときはバイパス（ドライがそのまま出ます。Output もかかりません）。切り替えは約40msのクロスフェードで、プチノイズが出ません |
| Delay | 0.00〜40.00 ms | 13.00 ms | 片側を遅らせる量。0.01ms刻み。変更時は補間＋平滑化でヨレやノイズを抑えます |
| Side | L Delay / R Delay | R Delay | どちら側を遅らせるか |
| Delay Level | -60〜0 dB | 0 dB | 遅れた側の音量。下げると効果が穏やかになります |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| Mode | Subtle / Vocal Wide / Guitar Wide / Extreme | Vocal Wide | 下のプリセット表の値を Delay／Side／Delay Level に一括設定します（Output と Mono Check は変わりません） |
| Mono Check | ON / OFF | OFF | ON で出力をモノラル化して試聴します（モノラル互換性の確認用）。切り替えはクロスフェード付き |

## プリセット（Mode）

| Mode | Delay | Side | Delay Level | 想定 |
|---|---|---|---|---|
| Subtle | 8 ms | R | -3 dB | ボーカルに薄く |
| Vocal Wide | 13 ms | R | 0 dB | 標準の広がり |
| Guitar Wide | 18 ms | R | 0 dB | ギター向けにやや広く |
| Extreme | 28 ms | R | 0 dB | 効果の限界確認用 |

- Mode を選んだ後は各ノブは自由に動かせます。Delay／Side／Delay Level のどれかがプリセット値と違っている間は、Mode の表示に「 *」が付きます（例：`Vocal Wide *`）。Output・Mono Check・ON/OFF の変更では「 *」は付きません。
- 「 *」を消してプリセット値に戻したいときは、Mode のメニューから同じ Mode をもう一度選んでください（プリセット値が再設定されます）。別の Mode に切り替えたときも、そのプリセット値が設定されます。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません（保存値がプリセットと違う場合は「 *」付きで表示されます）。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-26-intel ランナー）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool -show-build` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、上限（Intel 10.13／Apple Silicon 11.0）を超えた場合や、値が読み取れなかった場合に失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviDelayHS-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviDelay HS.vst3`
   - `ReviDelay HS.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviDelay HS.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviDelay HS.component` | `~/Library/Audio/Plug-Ins/Components/` |

旧名 Simple Haas（v1.0.0）をインストールしていた場合は、コピー先フォルダに残っている旧ファイル `Simple Haas.vst3` と `Simple Haas.component` を削除してください（残しておくと DAW の一覧に旧名と新名の両方が表示されます）。プラグインコードやパラメーター、保存形式は旧名のときと同じなので、既存プロジェクトで使っていた設定はそのまま引き継がれます。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviDelay HS.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviDelay HS.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviDelay HS**（keiso 製）が表示されれば成功です
3. モノラル素材（ボーカル等）で広がり、Delay／Side の効き、Mono Check でのモノラル試聴、ON/OFF を確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── Source/
│   ├── PluginProcessor.h/.cpp  ハース効果処理本体とパラメーター／プリセット
│   └── PluginEditor.h/.cpp     画面（ロータリー3つ＋Modeメニュー＋Sideコンボ＋ON/OFF＋Mono Check＋バージョン表示）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.1.0（2026-12-31）

- Simple Haas から **ReviDelay HS** に改名（プラグインコード・バンドルID・パラメーター・保存形式は不変で、既存プロジェクトはそのまま開けます）。成果物名は `ReviDelayHS-macOS`、バンドルファイル名は `ReviDelay HS.vst3` / `ReviDelay HS.component` になりました
- 画面のタイトル表示をプラグイン名のみに変更
- プリセット変更表示を追加：Delay／Side／Delay Level が選択中の Mode のプリセット値と違う間、Mode 表示に「 *」が付きます。同じ Mode を選び直すとプリセット値に戻ります
- Delay の初期値を 12.00 ms から 13.00 ms に変更（初期 Mode の Vocal Wide プリセットと一致させ、新規に挿した直後は「 *」が付かないようにしました。既存プロジェクトの保存値には影響しません）

### v1.0.0（2026-11-30）初版

## ライセンス

Copyright (C) 2026 keiso

このプロジェクトはフリーソフトウェアです。GNU Affero General Public License v3.0（AGPL-3.0）の条件のもとで利用できます。全文は同梱の LICENSE ファイルをご覧ください。

フレームワークには JUCE 8 を使用しており、JUCE の AGPLv3 オープンソースライセンスのもとで利用しています。

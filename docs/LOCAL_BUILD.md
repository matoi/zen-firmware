# ZEN と共通キーマップのローカルビルド

既存の `/Users/matoi/ghq/github.com/zmkfirmware/zmk-v0.3` west workspace と `.venv` を使う。
`justfile` は `/Users/matoi/ghq/github.com/matoi/zmk-config-roBa/justfile-for-zmk-repo` への既存シンボリックリンク。
ZEN のレシピ追加と `dir_common` の ghq パス修正は、この実体に反映される。

```sh
cd /Users/matoi/ghq/github.com/zmkfirmware/zmk-v0.3
just setup-zen                  # 存在しない ZEN 固有依存だけ取得。既存 checkout は更新しない
just check-zen
just build-zen pristine         # 通常使用: 右PMW3610トラックボール＋左通常キー

```

`setup-zen` は workspace・venv を再初期化しない。既存の共通モジュールと SDK が必要。
ZEN 固有の5モジュールは `zen-firmware/.local/modules/`、ccache は `.local/ccache/` に保存する。
`CCACHE_DIR` を設定済みならその指定を使う。`.local/` は Git の対象外。

通常は `just build-zen`（差分ビルド）、または `just build-zen pristine`（クリーンビルド）で現在の実機に必要な2本だけを生成する。
README の通常構成に合わせ、右は PMW3610 central、左はセンサーなし peripheral を選択する。

全バリエーションを検証するときは次を明示的に実行する。

```sh
just build-zen-all pristine
just verify-zen
```

## 個別レシピ

すべて省略可能な `pristine` 引数を持つ。既存インターフェースどおり、値が `pristine` のときのみ pristine にする。

- `build-zen-right-trackball-pmw3610-central`
- `build-zen-right-trackball-paw3222-central`
- `build-zen-right-trackpad-central`
- `build-zen-left-peripheral`
- `build-zen-left-trackball-pmw3610-peripheral`
- `build-zen-left-trackball-paw3222-peripheral`
- `build-zen-left-trackpad-peripheral`
- `build-zen-reset`

`scripts/build-local.py` が `build.yaml` から board・shield・snippet・artifact-name を読む。
複数 snippet は順序を保ってそれぞれ `-S` に渡す。生成物は `firmware/<artifact-name>.uf2`。
reset も `artifact-name: settings_reset` を明示した。
ビルドディレクトリは `app/build/<artifact-name>`、reset のみ `app/build/zen_settings_reset`。
既存の他キーボードのビルド・成果物・リンクには触れない。

## 50キーへの対応

物理順序は `12 + 12 + 14 + 12`。行列変換と物理レイアウトは変更しない。
共通の3×5コアを次の位置へ配置し、10レイヤーすべてに ZEN 用ラッパーを適用する。

| 行 | 左の共通5キー | 右の共通5キー | ZEN の追加キー |
|---|---|---|---|
| 上段 | 1–5 | 6–10 | 0、11 |
| 中段 | 13–17 | 18–22 | 12、23 |
| 下段 | 25–29 | 32–36 | 24、30、31、37 |
| 最下段 | 左7キー: 38–44 | 右5キー: 45–49 | 共通の親指は43・44と45・46 |

共通の開始位置計算はキー間の区間長で調整する。
`LN_KEYNUM=1` は最初の外側キー、`LT/RT/LM/RM/LB/RB_KEYNUM=5/7/5/7/7/6` は次の共通コアまでの距離。
数値行は生成せず、ラッパーが実際の行と追加キーを出力する。
左7キーは ZEN 側で各 `*_LH_ADD` を5キー分定義し、共通の親指2キーを加える。
`KEY_POSITIONS_L/R` はそれぞれ物理的な26キー／24キー、最下段は7キー／5キーを列挙する。
`common.keymap` への変更は不要で、ユーザーの未コミット差分をそのまま使用する。

デフォルトはZEN専用の設定で、以下の位置を上書きする。他キーボードの共通定義は変更しない。

| 位置 | Default の動作 |
|---|---|
| 0、12 | Escape、Tab |
| 11、23、37 | 中クリック、左クリック、右クリック |
| 22 | タップ `;`、長押し右Shift。mod-morph を介さない共通 `r_mt_sft` を使用 |
| 30、31 | CDIS on（日本語）、CDIS off（英語） |
| 38、39、40、41 | 左、右、上、下矢印 |
| 42 | `SWAP_PREV_L`：タップ Alt+GUI+Tab、長押し Window |
| 47 | `SWAP_PREV_R`：タップ Alt+GUI+Tab、長押し Window |
| 48、49 | バックスラッシュ、Enter |

その他は保持する。位置42／47は左右のSWAP_PREV、43／46はタップSpace・長押しMedia、44／45はタップShift・長押しNumsym。
Systemへのコンボは位置25＋38（Z＋左矢印）、37＋49（右クリック＋Enter）。
既存の他レイヤーのbindingsとコンボ位置は変更しないが、`&trans` は変更後のDefaultを参照する。
USB/BLE・BT選択／消去・reset／bootloader は既存のFunction／Systemに残る。
旧 BT_CLR コンボは位置28＋29、対象レイヤーは `LY_NMSM`。

`include/zen/layers.h` が CDIS と pointing の設定を宣言し、共通の `common-const.h` を読む。
keymap、right overlay、左右の pointing snippets が同じヘッダーを使う。
レイヤー順は Default=0、ChordInput=1、Numsym=2、Function=3、Window=4、Media=5、System=6、Scroll=7、Mouse=8、Temp=9。
入力変換、倍率、左右 split の transport ID は保持する。
ZEN の入力リスナーから `zip_temp_layer` の設定を削除し、ポインター操作による自動マウスレイヤー切り替えは無効にする。共通のレイヤー定義と手動 Scroll は保持する。
DTS の unit address だけは `@10/@11/@12` を16進表記の `@a/@b/@c` に修正した（`reg` は10/11/12のまま）。

## モジュールとローカル ZMK 修正

ZEN 自体を `ZMK_EXTRA_MODULES` に含め、board_root・dts_root・snippet_root とドライバを利用する。
`zephyr/module.yml` に明示的な `name: zen-firmware` を追加し、パス末尾 `..` がモジュール名と解釈される問題を防ぐ。
ビルドヘルパーでもモジュールパスを正規化する。
`CMakeLists.txt` の ZEN ヘッダーと IQS7211E ヘッダーはモジュール自身のディレクトリから参照する。

| モジュール | リモート | revision |
|---|---|---|
| zmk-component-bmp-boost | sekigon-gonnoc | v0.2 |
| zmk-feature-status-led | sekigon-gonnoc | main |
| zmk-driver-paw3222 | sekigon-gonnoc | torabo-tsuki |
| zmk-feature-cdc-acm-bootloader-trigger | sekigon-gonnoc | v0.2 |
| zmk-feature-non-lipo-battery-management | sekigon-gonnoc | main |
| zmk-helpers | urob | v0.3 |
| zmk-auto-layer | matoi（ローカル配置は urob 配下） | feat/strict-modifiers |
| zmk-adaptive-key | urob | main |
| zmk-tri-state | dhruvinsh | main |
| zmk-chord-input-system | matoi | main |
| zmk-config-common | matoi | main（ローカルは ahead 2＋既存未コミット変更） |
| zmk-scroll-snap | kot149 | v1 |
| zmk-adaptive-scroll-snap | matoi | main |
| zmk-behavior-mouse-key-toggle-on-off | matoi | main |

現在の ZMK v0.3 の `app/src/pointing/input_processor_temp_layer.c` には、複数ノードの条件マクロが演算子なしで展開される不具合がある。
共通キーマップの `ztl_thm_mkp` と ZEN の `zip_temp_layer` が共存すると顕在化するため、ローカル ZMK で修正した。
遅延処理が常に `DEVICE_DT_INST_GET(0)` を操作する問題も修正し、キューに対象 device を保持、タイマーを各 device に分離した。
ホスト回帰テストは実際の修正済みソースを RTOS スタブとともにコンパイルする。

```sh
python3 /Users/matoi/ghq/github.com/matoi/zen-firmware/tests/temp-layer/run.py \
  /Users/matoi/ghq/github.com/zmkfirmware/zmk-v0.3
```

`config/west.yml` には共通依存を追加したが、ZMK の公開 revision は既存の `zmkfirmware/zmk@v0.3` を維持する。
公開CIとローカル `local/v0.3-patched` は同一ではない。公開CIでは上記 temp-layer 修正の移植が必要であり、今回 GitHub Actions の実行・公開ブランチ変更・コミット・push は行っていない。
共通設定のローカル ahead 2／未コミット変更も公開 main には含まれないため、公開CIがローカルと同じキーマップ動作になるとは限らない。

## 検証と実機確認

全8構成の pristine ビルドと非空 UF2 を確認済み。
`verify-zen` は生成済み EDT/CMakeCache/UF2 を読み、次を検証する。

- board、shield、snippet の順序、ZMK_CONFIG が build.yaml と一致
- ZEN 7構成の10レイヤーがそれぞれ50 bindings、物理レイアウトと変換も50キー
- 各構成618件の key position 参照が0〜49、共通コンボが意図した物理位置
- scroller=7、入力リスナーに自動レイヤープロセッサがないこと、BT_CLR コンボ=2
- モジュール名の重複なし、firmware の UF2 がビルド出力と完全一致

settings_reset は標準 reset shield のため ZEN の50キー検証対象外。
既存29公開ビルドレシピの pristine dry-run は作業開始時から完全一致した。
ホストテストでは2 device の独立した有効化／タイムアウト、除外位置、typing idle、範囲外レイヤー、0〜3インスタンスの購読マクロを検証した。

ビルドには既存設定由来の警告が残る：peripheral の USB 無効化、reset の電池ノード不在、非推奨 `NRF_STORE_REBOOT_TYPE_GPREGRET`、非pointing peripheral の未使用変数、標準 settings_reset の空キー配列に関する警告。
ZEN の bindings 不一致や未定義ノード／マクロ、モジュール名衝突はない。
BLE接続・左右からの入力転送・各センサーの向き／速度・スクロール・同時入力・Studio・電池残量・bootloader復帰は実機で確認する必要がある。書き込みは行っていない。


## PMW3610 の adaptive scroll snap

現在の右 PMW3610 の Scroll レイヤーでは、LisM と同じ `horizontal-angle-degrees = <22>` を使用する。
処理順は X/Y 入れ替え＋Y反転 → XYからwheelへ変換 → adaptive snap → 従来の1/20 scaler。
通常のポインター移動（X/Y入れ替え、800 CPI）とオートマウス無効は維持する。
その他の値はモジュール既定値：evidence-cap=12、history-decay=3/4、acquire-frames=3、switch-frames=2、switch-threshold=2/1、idle-reset=200ms。
ローカルでは既存の `/Users/matoi/ghq/github.com/matoi/zmk-adaptive-scroll-snap` を `modules_zen` に追加して使用する。
LisM のセンサー回転角と directional scaler は、この変更には含めない。

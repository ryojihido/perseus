# 二つの星の庭　ペルセウス座二重星団

## 描画の再現

2mass.csv と同じフォルダで C++17 のコンパイラを使います。星像の描画、色温度・密度の計算は標準ライブラリだけで完結します。

```sh
g++ -std=c++17 -O3 -ffast-math Perseus.cpp -o perseus
./perseus
convert DoubleCluster.ppm DoubleCluster.png
```

最終行は ImageMagick 6 での形式変換です。7 では convert を magick に変更してください。Windows では実行ファイル名を perseus.exe にして実行できます。出力は画像 DoubleCluster.ppm、明るい点源の密度図 density.pgm、画面内の点源表 sources.csv です。コンパイラと演算環境によって最下位桁が変わることがあります。

## 取得した星表

[IRSA TAP](https://irsa.ipac.caltech.edu/TAP/sync) から 2026-12-13 に CSV で取得。2MASS All-Sky Point Source Catalog (fp_psc) の一部、62,146 行です。

```sql
SELECT ra,dec,j_m,h_m,k_m,j_cmsig,h_cmsig,k_cmsig,ph_qual,cc_flg
FROM fp_psc
WHERE CONTAINS(POINT('ICRS',ra,dec),CIRCLE('ICRS',35.0,57.135,0.88))=1
```

2mass.csv SHA-256 は dc95ef14a95646883705f75a3b2f32c69a44aeeb0f324b2f40c855e6edbfd9a9 です。

## 画面と数値

- J、H、Ks の測光品質がそれぞれ A～E で cc_flg が 000 の 39,187 点を採用。画面内の中心をもつのは 13,119 点で、そのうち 8,041 点が AAA。画面外の星も光の裾とカーネル密度推定に使いました。D や E には不確かさの大きい測定が含まれます。明るい星を描き残す目的で採用しました。星団への所属による選別はしていません。
- 赤経 35.125°、赤緯 +57.140° を中心とする心射図法。東が左、北が上の図を時計回りに 19° 回転。横幅は接平面で 65 分角に相当します。sources.csv の x_pixel と y_pixel は左上隅を原点とし、右と下が正です。
- [IRSA の換算表](https://irsa.ipac.caltech.edu/data/2MASS/docs/releases/allsky/faq.html) に従い、各等級 m を Fν = F0 × 10^(-0.4m) に換算。J・H・Ks の代表波長は 1.235、1.662、2.159 µm、ゼロ等級の F0 はそれぞれ 1594、1024、666.7 Jy。黒体の Bν の対数に自由な定数を加え、等級誤差に 0.04 等の誤差を二乗和で加えて重みづけし、1,000～40,000 K で残差を最小化しました。T_color_K は見かけの色温度です。星間減光、赤外超過、スペクトル線、測光誤差などの影響を受けます。フィルター応答全体の積分や大気モデルによる有効温度の測定は行っていません。
- all_per_arcmin2 は選択した全点源、Jlt13.5_per_arcmin2 は J が 13.5 等より明るい点源の天球面上の数密度です。標準偏差 1.22 分角の正規化ガウス核を使用。画面内の明るい点源は 2,387 個。星の重なりや明るい星の周囲のカタログ欠落が密度に影響するため、星団間の物理的な密度比較には使えません。
- 3 波長の重み付き平均等級から描画強度を計算し、見かけの色温度と H の相対的な強度で疑似カラーをつけました。青い光の広がりは密度と光量の可視化です。ガスの観測を示すものではありません。回折光、散乱光、粒状感と階調圧縮は演出です。個別の望遠鏡の応答を再現したものではありません。

[測光フラグ](https://irsa.ipac.caltech.edu/data/2MASS/docs/releases/allsky/doc/sec2_2a.html) ・ [二重星団の解説](https://science.nasa.gov/mission/hubble/science/explore-the-night-sky/hubble-caldwell-catalog/caldwell-14/)

## Data credits

2MASS All-Sky Catalog of Point Sources, Cutri et al. (2003), NASA/IPAC Infrared Science Archive.
Data products from the Two Micron All Sky Survey, a joint project of the University of Massachusetts and IPAC/Caltech, funded by NASA and the National Science Foundation.

## 4 段階のプレビュー

上記の手順で DoubleCluster.ppm を出力してから、同じフォルダで次を実行します。

```sh
g++ -std=c++17 -O3 Stages.cpp -o stages
./stages
```

stage1.ppm から stage4.ppm は NGC 884 付近の同じ範囲です。最初の 3 枚は各処理の役割を説明するために簡略化した比較図です。最後の 1 枚は原寸画像からの切り出しです。サイトでは JPEG に変換しています。

## 著作権表示

自作ソフトウェアと付属文書には同梱の MIT License を適用します。2MASS の観測データの権利は提供元に帰属し、ライセンスの対象外です。

Skrutskie et al. (2006), The Two Micron All Sky Survey (2MASS), AJ 131, 1163. https://doi.org/10.1086/498708

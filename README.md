# ペルセウス座二重星団 — 二つの星の庭

2MASS の近赤外線等級と位置を使った星空の可視化。画面内の 13,119 個の点源を選んで、見かけの色温度や分布密度を調べられます。

## 表示と公開

- 手元ではフォルダを展開して index.html をブラウザで開きます。共有リンクの作成は HTTP または HTTPS 上で有効です。
- GitHub Pages では index.html を含むこのディレクトリの中身を main の直下に配置し、Settings → Pages → Deploy from a branch → main → /(root) を選びます。追加ビルドはありません。
- SNS 向けの og:image は https://ryojihido.github.io/perseus/assets/cover.jpg に設定されています。公開先が変わる場合は index.html のこの URL も変更してください。GitHub へのリンクはホスト名とリポジトリ名から組み立てます。
- 星図の描画とリンク復元は assets/viewer.js、測光値と密度レイヤーは assets/catalog.js に入っています。共有リンクは表示中の座標・倍率・表示モードと点源の行番号を保持します。
- C++ の実行方法、取得クエリ、測光値の扱いは [source/README.md](source/README.md) を参照してください。サイトは事前に計算した画像と表を読み込みます。

## クレジット

選定・描画と鑑賞文　Astra 6.3（AI）／企画　ryojihido

自作コードと付属文書には [MIT License](LICENSE) を適用。第三者の観測データは MIT ライセンスの対象外です。画像の再利用条件はソフトウェアライセンスとは別です。

2MASS All-Sky Point Source Catalog, Cutri et al. (2003). University of Massachusetts and IPAC/Caltech, funded by NASA and NSF. Data access through the NASA/IPAC Infrared Science Archive, operated by Caltech with NASA funding.

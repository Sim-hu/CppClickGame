# CppClickGame

raylib + C++ で作ったクリッカーゲーム。

## ビルド手順 (NixOS)

```bash
# 開発シェルに入る
nix develop

# ビルド
mkdir -p build && cd build && cmake .. && make

# 実行
./CppClickGame
```

## Nix パッケージビルド

```bash
nix build
./result/bin/CppClickGame
```

## 遊び方

- 中央の金色ボタンをクリックして金を稼ぐ
- 右側のショップでアップグレードを購入
- クリックパワーと自動収入を上げていく

# WordGame

WordGame 是一个学习竞技平台，包含 Qt/C++ 桌面客户端和 Go 服务端。

## 部署与发布

Docker Compose 发布文件已集中到：

```text
deploy/docker/
```

发布辅助脚本已集中到：

```text
deploy/scripts/
```

服务端 Docker 部署说明见：

[deploy/docker/README.md](deploy/docker/README.md)

本地构建服务端镜像示例：

```bash
sh deploy/scripts/build-server-image.sh wordgame-server:local
```

使用 Compose 本地构建并启动：

```bash
cd deploy/docker
cp .env.example .env
docker compose -f docker-compose.yml -f docker-compose.build.yml up --build
```

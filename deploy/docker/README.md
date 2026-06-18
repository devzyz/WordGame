# WordGame 服务端 Docker 部署

本目录用于通过 Docker Compose 启动 WordGame 服务端。

Compose 会启动：

- PostgreSQL 数据库
- 数据库迁移和官方数据初始化任务
- WordGame Go 服务端

## 前置条件

需要先安装：

- Docker
- Docker Compose

验证命令：

```bash
docker --version
docker compose version
```

## 1. 获取部署文件

推荐从 GitHub Release 下载服务端部署包，例如：

```text
wordgame-docker-compose-v0.1.0.zip
```

解压后进入目录：

```bash
cd wordgame-docker-compose-v0.1.0
```

如果是从源码仓库运行，则进入：

```bash
cd deploy/docker
```

## 2. 配置 .env

复制模板：

```bash
cp .env.example .env
```

编辑 `.env`：

```dotenv
WORDGAME_SERVER_IMAGE=your-dockerhub-user/wordgame-server:v0.1.0

POSTGRES_DB=wordgame
POSTGRES_USER=wordgame
POSTGRES_PASSWORD=change-me-to-a-strong-database-password

SERVER_PORT=9060
WORDGAME_JWT_SECRET=change-me-to-a-long-random-secret
WORDGAME_JWT_ACCESS_EXPIRE_MINUTES=30
WORDGAME_JWT_REFRESH_EXPIRE_HOURS=72
GIN_MODE=release
```

必须修改：

```dotenv
WORDGAME_SERVER_IMAGE=你的DockerHub镜像地址
POSTGRES_PASSWORD=数据库强密码
WORDGAME_JWT_SECRET=JWT随机长密钥
```

`POSTGRES_DB` 和 `POSTGRES_USER` 可以先保持默认。

Windows PowerShell 可以使用本目录脚本生成密码和密钥：

```powershell
powershell -ExecutionPolicy Bypass -File .\generate-postgres-password.ps1
powershell -ExecutionPolicy Bypass -File .\generate-jwt-secret.ps1
```

## 3. 拉取镜像

配置好 `.env` 后，可以先手动拉取服务端镜像：

```bash
docker compose pull
```

这会拉取：

- `postgres:16-alpine`
- `.env` 中 `WORDGAME_SERVER_IMAGE` 指定的服务端镜像

也可以跳过这一步，直接执行启动命令。`docker compose up -d` 会在本地没有镜像时自动拉取。

## 4. 一键启动

```bash
docker compose up -d
```

启动后查看状态：

```bash
docker compose ps
```

查看服务端日志：

```bash
docker compose logs -f server
```

查看迁移日志：

```bash
docker compose logs migrate
```

## 5. 验证服务

服务端默认暴露到宿主机端口 `9060`。

访问：

```text
http://localhost:9060/ping
```

如果使用服务器部署，把 `localhost` 换成服务器 IP 或域名。

客户端服务端地址默认应配置为：

```text
http://localhost:9060
```

## 6. 停止和清理

停止服务：

```bash
docker compose down
```

停止服务并删除数据库、上传资源等持久化数据：

```bash
docker compose down -v
```

谨慎使用 `-v`，它会清空数据库数据。

## 7. 更新服务端镜像

修改 `.env` 中的镜像版本，例如：

```dotenv
WORDGAME_SERVER_IMAGE=your-dockerhub-user/wordgame-server:v0.1.1
```

然后执行：

```bash
docker compose pull
docker compose up -d
```

## 8. 本地构建测试

如果你是开发者，还没有把镜像推送到 Docker Hub，可以使用本地构建方式：

```bash
docker compose -f docker-compose.yml -f docker-compose.build.yml up --build
```

此时会使用：

```text
../../Server/Dockerfile
```

从本地服务端源码构建镜像。

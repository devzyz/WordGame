# Docker Compose 发布说明

本文说明 `deploy/docker` 下的 Docker Compose 配置，以及还需要确认的发布信息。

## 还需要确认的内容

1. Docker Hub 用户名：用于替换 `.env.example` 中的 `your-dockerhub-user`。
2. 镜像仓库名：建议使用 `wordgame-server`。
3. 初始版本号：建议第一次发布使用 `v0.1.0`，同时推送 `latest`。
4. 官方词书内容：当前内置 `基础英语词汇`、20 个基础单词、两个竞赛挑战。
5. 客户端发布地址：后续需要确认放在 GitHub Release 还是其他下载地址。

## Docker Compose 是什么

Docker Compose 用一个 `docker-compose.yml` 文件描述一组容器如何一起启动。

本项目服务端需要：

- PostgreSQL 数据库
- 数据库迁移初始化
- Go 服务端

用户最终只需要在本目录执行：

```bash
docker compose up -d
```

Compose 会自动拉取镜像、创建容器和数据卷、启动数据库、执行迁移和官方数据导入、启动服务端。

## 当前服务说明

### postgres

`postgres` 使用官方 `postgres:16-alpine` 镜像。

它负责保存服务端业务数据，使用 `postgres_data` volume 持久化：

```yaml
volumes:
  - postgres_data:/var/lib/postgresql/data
```

当前没有配置 `ports`，所以 PostgreSQL 不暴露到宿主机。服务端容器仍然可以通过 Compose 内部网络访问 `postgres:5432`。

### migrate

`migrate` 使用和服务端相同的镜像：

```yaml
image: ${WORDGAME_SERVER_IMAGE:-wordgame-server:local}
```

它等待 PostgreSQL 健康后执行：

```yaml
command: ["sh", "/app/scripts/migrate-and-seed.sh"]
```

该脚本会创建表结构，并导入官方词书和竞赛挑战。执行成功后容器退出。

### server

`server` 是 Go 服务端容器。

它会等待：

- `postgres` 健康
- `migrate` 成功结束

然后启动 HTTP 服务。

端口映射：

```yaml
ports:
  - "${SERVER_PORT:-9060}:9060"
```

默认访问地址：

```text
http://localhost:9060
```

上传资源保存在 `server_storage` volume 中：

```yaml
volumes:
  - server_storage:/app/storage
```

## 环境变量

复制模板：

```bash
cp .env.example .env
```

必须修改：

```dotenv
WORDGAME_SERVER_IMAGE=your-dockerhub-user/wordgame-server:v0.1.0
POSTGRES_PASSWORD=change-me-to-a-strong-database-password
WORDGAME_JWT_SECRET=change-me-to-a-long-random-secret
```

Windows PowerShell 可以用本目录下的脚本生成：

```powershell
powershell -ExecutionPolicy Bypass -File .\generate-postgres-password.ps1
powershell -ExecutionPolicy Bypass -File .\generate-jwt-secret.ps1
```

然后把输出分别填入：

```dotenv
POSTGRES_PASSWORD=生成的数据库密码
WORDGAME_JWT_SECRET=生成的JWT密钥
```

## 正式启动

在 `deploy/docker` 目录执行：

```bash
docker compose up -d
```

查看状态：

```bash
docker compose ps
```

查看日志：

```bash
docker compose logs -f server
```

停止：

```bash
docker compose down
```

停止并清空数据库和上传资源：

```bash
docker compose down -v
```

## 本地构建验证

服务端镜像还没推送到 Docker Hub 时，先在 `.env` 中写：

```dotenv
WORDGAME_SERVER_IMAGE=wordgame-server:local
```

然后执行：

```bash
docker compose -f docker-compose.yml -f docker-compose.build.yml up --build
```

`docker-compose.build.yml` 会使用 `../../Server/Dockerfile` 构建本地镜像。

## 推送 Docker Hub

示例：

```bash
docker tag wordgame-server:local <dockerhub-user>/wordgame-server:v0.1.0
docker tag wordgame-server:local <dockerhub-user>/wordgame-server:latest
docker push <dockerhub-user>/wordgame-server:v0.1.0
docker push <dockerhub-user>/wordgame-server:latest
```

## 常见问题

### 为什么数据库端口不暴露？

客户端不直接连数据库，只连接 Go 服务端。数据库只需要给服务端容器访问，所以不暴露宿主机端口更稳。

### 为什么 migrate 和 server 使用同一个镜像？

迁移 SQL 和脚本已经打包在服务端镜像内。这样用户不需要下载整个源码仓库，也不需要本地存在 `Server/migrations`。

### 为什么暂时不使用迁移版本表？

当前先使用简单策略：每次启动执行全部 SQL，所有 SQL 保持可重复执行。后续表结构稳定后，可以引入迁移版本表或专门迁移工具。

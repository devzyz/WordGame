package config

import (
	"fmt"
	"net"
	"net/url"
	"os"
	"path/filepath"
	"strconv"
	"sync"

	"github.com/goccy/go-yaml"
)

const configFile = "configs/config.yaml"

var (
	config   Config
	loadErr  error
	loadOnce sync.Once // 单例加载器，保证Do里面的函数在整个生命周期中只执行一次
)

// Config是项目总配置
// 配置文件位置固定为 configs/config.yaml，便于统一管理数据库、JWT和服务端口
type Config struct {
	Server   ServerConfig   `yaml:"server"`
	Database DatabaseConfig `yaml:"database"`
	JWT      JWTConfig      `yaml:"jwt"`
	Storage  StorageConfig  `yaml:"storage"`
}

// ServerConfig是HTTP服务配置，服务器监听的端口号
type ServerConfig struct {
	Port string `yaml:"port"`
}

// DatabaseConfig是PostgreSQL数据库配置
type DatabaseConfig struct {
	// 数据库ip地址
	Host string `yaml:"host"`

	// 数据库端口号
	Port string `yaml:"port"`

	// 数据库用户名
	User string `yaml:"user"`

	// 数据库密码
	Password string `yaml:"password"`

	// 当前使用的数据库名
	Name string `yaml:"name"`

	// SSLMode控制PostgreSQL是否使用SSL
	// 本地或虚拟机Docker开发环境通常使用disable
	SSLMode string `yaml:"sslmode"`
}

// JWTConfig是JWT签发和校验配置
type JWTConfig struct {
	// jwt鉴权的密钥
	Secret string `yaml:"secret"`

	// AccessToken有效期分钟数
	AccessExpireMinutes int `yaml:"access_expire_minutes"`

	// RefreshToken有效期小时数
	RefreshExpireHours int `yaml:"refresh_expire_hours"`
}

// StorageConfig是服务端资源文件存储配置
type StorageConfig struct {
	// Root是头像、音频等资源文件的本地存储根目录
	Root string `yaml:"root"`
}

// 加载config文件
func Load() Config {
	// 单例加载器，执行config.yaml的加载
	loadOnce.Do(func() {
		config, loadErr = loadFromFile()
	})

	// 如果加载失败，则报错
	if loadErr != nil {
		panic(loadErr)
	}

	return config
}

// loadFromFile执行实际的配置文件读取和解析
func loadFromFile() (Config, error) {
	path, err := findConfigFile()
	if err != nil {
		return Config{}, err
	}

	data, err := os.ReadFile(path)
	if err != nil {
		return Config{}, fmt.Errorf("读取配置文件失败: %w", err)
	}

	var cfg Config
	if err := yaml.Unmarshal(data, &cfg); err != nil {
		return Config{}, fmt.Errorf("解析配置文件失败: %w", err)
	}
	if cfg.Storage.Root == "" {
		cfg.Storage.Root = "storage"
	}
	if err := applyEnvOverrides(&cfg); err != nil {
		return Config{}, err
	}

	return cfg, nil
}

// applyEnvOverrides用环境变量覆盖配置文件，便于Docker和部署环境注入差异化配置。
func applyEnvOverrides(cfg *Config) error {
	overrideString("WORDGAME_SERVER_PORT", &cfg.Server.Port)
	overrideString("WORDGAME_DB_HOST", &cfg.Database.Host)
	overrideString("WORDGAME_DB_PORT", &cfg.Database.Port)
	overrideString("WORDGAME_DB_USER", &cfg.Database.User)
	overrideString("WORDGAME_DB_PASSWORD", &cfg.Database.Password)
	overrideString("WORDGAME_DB_NAME", &cfg.Database.Name)
	overrideString("WORDGAME_DB_SSLMODE", &cfg.Database.SSLMode)
	overrideString("WORDGAME_JWT_SECRET", &cfg.JWT.Secret)
	overrideString("WORDGAME_STORAGE_ROOT", &cfg.Storage.Root)

	if err := overrideInt("WORDGAME_JWT_ACCESS_EXPIRE_MINUTES", &cfg.JWT.AccessExpireMinutes); err != nil {
		return err
	}
	if err := overrideInt("WORDGAME_JWT_REFRESH_EXPIRE_HOURS", &cfg.JWT.RefreshExpireHours); err != nil {
		return err
	}

	return nil
}

func overrideString(key string, target *string) {
	if value := os.Getenv(key); value != "" {
		*target = value
	}
}

func overrideInt(key string, target *int) error {
	value := os.Getenv(key)
	if value == "" {
		return nil
	}

	parsed, err := strconv.Atoi(value)
	if err != nil {
		return fmt.Errorf("解析环境变量%s失败: %w", key, err)
	}

	*target = parsed
	return nil
}

// 查找config.yaml文件的位置 "configs/config.yaml"
func findConfigFile() (string, error) {
	// 拿到当前目录
	dir, err := os.Getwd()
	if err != nil {
		return "", fmt.Errorf("获取当前工作目录失败: %w", err)
	}

	// 一直查找
	for {
		// 因为配置文件放到根目录的configs下了，所以只需要拼接看一下有没有"configs/config.yaml"
		// 没有就去父目录查找，可在根目录中找到这个东西
		path := filepath.Join(dir, configFile)
		if _, err := os.Stat(path); err == nil {
			return path, nil
		}

		// 当前目录找不到，就去父目录查找
		parent := filepath.Dir(dir)
		if parent == dir {
			break
		}
		dir = parent
	}

	return "", fmt.Errorf("找不到配置文件 %s", configFile)
}

// PostgresURL将数据库配置组装成pgx可以使用的PostgreSQL连接字符串
func (c Config) PostgresURL() string {
	// 组装数据库url
	u := &url.URL{
		Scheme: "postgres",
		User:   url.UserPassword(c.Database.User, c.Database.Password),
		Host:   net.JoinHostPort(c.Database.Host, c.Database.Port),
		Path:   c.Database.Name,
	}

	q := u.Query()
	q.Set("sslmode", c.Database.SSLMode)
	u.RawQuery = q.Encode()

	return u.String()
}

# Switcher V2 - C语言版本

这是Switcher V2的C语言实现版本，保持了与Go版本相同的功能。

## 功能特性

- 多规则TCP端口转发
- 支持普通模式（顺序尝试目标）
- 支持正则模式（基于第一个数据包的内容匹配）
- IP黑名单支持
- 可配置的日志级别
- 多线程并发处理

## 依赖

- gcc编译器
- pthread库（POSIX线程）
- cJSON库（用于JSON解析）

### 安装依赖

#### Ubuntu/Debian
```bash
sudo apt-get install build-essential libcjson-dev
```

#### CentOS/RHEL
```bash
sudo yum install gcc make cjson-devel
```

#### Arch Linux
```bash
sudo pacman -S gcc make cjson
```

#### macOS
```bash
brew install cjson
```

## 编译

```bash
make
```

这将生成可执行文件 `switcher`

## 使用方法

```bash
./switcher
```

或者指定配置文件路径：

```bash
./switcher --config /path/to/config.json
```

或

```bash
./switcher -c /path/to/config.json
```

## 配置文件

配置文件格式与Go版本完全相同，请参考原README.md中的配置说明。

配置文件示例（config.json）：

```json
{
  "log_level": "debug",
  "rules": [
    {
      "name": "普通模式示例",
      "listen": "0.0.0.0:1234",
      "enable_regexp": false,
      "blacklist": {
        "1.2.3.4": true,
        "114.114.114.114": true
      },
      "targets": [
        {
          "address": "127.0.0.1:80"
        }
      ]
    },
    {
      "name": "正则模式示例",
      "listen": "0.0.0.0:5555",
      "enable_regexp": true,
      "first_packet_timeout": 5000,
      "blacklist": null,
      "targets": [
        {
          "regexp": "^(GET|POST|HEAD|DELETE|PUT|CONNECT|OPTIONS|TRACE)",
          "address": "127.0.0.1:80"
        },
        {
          "regexp": "^SSH",
          "address": "127.0.0.1:22"
        }
      ]
    }
  ]
}
```

## 清理

```bash
make clean
```

## 注意事项

1. C版本使用POSIX正则表达式库，正则表达式语法遵循POSIX ERE标准
2. 程序需要root权限才能绑定1024以下的端口
3. 按Ctrl+C可以优雅地退出程序

## 与Go版本的区别

- 使用cJSON库进行JSON解析
- 使用POSIX regex库进行正则匹配
- 使用pthread进行多线程处理
- 日志格式略有不同但包含相同信息
- 性能特性可能因实现语言而略有不同

## 开源协议

BSD 3-Clause License

☁️ WebDAV Client – Универсальный доступ к облачным дискам
Мощный консольный клиент для работы с WebDAV-серверами (Nextcloud, ownCloud, Яндекс.Диск, и др.)
Реализован на 7 языках программирования – выбирайте свой!

✨ Возможности
🌐 Поддержка WebDAV – работа с любыми серверами, реализующими протокол WebDAV (RFC 4918).

🔐 Аутентификация – Basic и Digest (где поддерживается).

🔒 SSL/TLS – защищённое соединение (проверка сертификатов или отключение).

📂 Операции с файлами и папками:

ls – список содержимого каталога (с деталями).

get – скачивание файла.

put – загрузка файла.

mkdir – создание папки.

rm – удаление файла или папки (рекурсивно).

mv – перемещение/переименование.

📊 Прогресс-бар – индикация хода передачи файлов.

⚡ Пакетный режим – выполнение команд из файла.

🖥️ Интерактивная оболочка – как в FTP-клиенте.

🧩 Гибкие настройки – таймаут, игнорирование сертификатов, прокси.

📦 Поддерживаемые языки
Язык	Версия	Файл	Основная библиотека
Python	3.8+	webdav_client.py	requests, webdavclient3
Go	1.18+	webdav_client.go	golang.org/x/net/webdav + net/http
Rust	1.60+	webdav_client.rs	webdav / reqwest
JavaScript	Node.js 14+	webdav_client.js	webdav
C#	.NET 6+	webdav_client.cs	WebDAVClient
Java	11+	WebdavClient.java	sardine
C++	C++17	webdav_client.cpp	libcurl + libxml2
🚀 Быстрый старт
1. Склонируйте репозиторий
bash
git clone https://github.com/yourname/webdav-client.git
cd webdav-client
2. Установите зависимости и запустите
Python

bash
pip install webdavclient3 requests
python webdav_client.py --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Go

bash
go mod init webdav_client
go get golang.org/x/net/webdav
go run webdav_client.go --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Rust (сборка)

bash
cargo new webdav_client
# добавьте зависимости в Cargo.toml
cargo run -- --url https://example.com/remote.php/dav/files/user/ -u user -p pass
JavaScript (Node.js)

bash
npm install webdav
node webdav_client.js --url https://example.com/remote.php/dav/files/user/ -u user -p pass
C#

bash
dotnet new console -n webdav_client
dotnet add package WebDAVClient
dotnet run -- --url https://example.com/remote.php/dav/files/user/ -u user -p pass
Java (сборка с Maven/Gradle)

bash
javac -cp .:sardine.jar WebdavClient.java
java -cp .:sardine.jar WebdavClient --url https://example.com/remote.php/dav/files/user/ -u user -p pass
C++ (с libcurl)

bash
g++ -std=c++17 -I/usr/include/curl webdav_client.cpp -lcurl -o webdav_client
./webdav_client --url https://example.com/remote.php/dav/files/user/ -u user -p pass
📋 Пример сессии
text
$ python webdav_client.py --url https://demo.nextcloud.com/remote.php/dav/files/demo/ -u demo -p demo
Connected to https://demo.nextcloud.com/remote.php/dav/files/demo/
webdav> ls
drwxr-xr-x  Documents
-rw-r--r--  readme.txt   (123 B)
webdav> get readme.txt
Downloading readme.txt... [====================================] 100% 123B
webdav> put local.txt
Uploading local.txt... [====================================] 100% 456B
webdav> mkdir backup
webdav> mv readme.txt backup/
webdav> exit
⚙️ Опции командной строки
Флаг	Описание
--url <url>	Базовый URL WebDAV (обязательно)
-u, --user <user>	Имя пользователя
-p, --password <pass>	Пароль
-c, --command <cmd>	Выполнить одну команду и завершить
-b, --batch <file>	Выполнить команды из файла
-k, --insecure	Отключить проверку SSL-сертификата
-v, --verbose	Подробный вывод
-h, --help	Справка
Если запущено без -c или -b, открывается интерактивная оболочка.

📄 Лицензия
MIT – свободно используйте, модифицируйте и распространяйте.

🤝 Вклад
Приветствуются pull request'ы! Если хотите добавить новый язык или улучшить существующий – создавайте issue.

🧠 Авторы
Проект создан в образовательных целях для демонстрации работы с WebDAV на разных языках.

Теперь переходим к коду. Ниже представлены реализации на 7 языках.
Первая строка каждого файла – имя файла (скопируйте вместе с кодом).
    

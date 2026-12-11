# Лабораторные по OS

#### Мирошниченко Антон 932321

## Сборка и запуск

### Лабораторная 1

Скачайте файл из папки lab1.

Откройте терминал в папке с lab1.c и введите:
```bash
cc -Wall -Wextra -pthread lab1.c -o lab1
./lab1
```

Результат работы с командой time:

<img width="344" height="169" alt="1" src="https://github.com/user-attachments/assets/91eb1962-c80b-42ac-94c5-414e6cb855c5" />

### Лабораторная 2

Скачайте файл из папки lab2.

Откройте терминал в папке с lab2.c и введите:
```bash
cc -Wall -Wextra lab2.c -o lab2
./lab2 5555
```

Попробуйте подкючиться из других окон терминала командой:

```bash
nc localhost 5555
```

Далее отправьте сообщения серверу.

Отправьте сигнал SIGHUP:

```bash
kill -HUP <PID>
```

Закройте рабочее соединение, нажав Ctrl+C в его терманале.

Остановите сервер, нажав Ctrl+C в терминале, откуда запускали сервер.

Пример вывода сервера:

<img width="468" height="163" alt="2" src="https://github.com/user-attachments/assets/f081c924-3ffe-44a9-9e70-491533267895" />

### Лабораторная 3

Скачайте файлы из папки lab3.

Установите виртуальную машину с Ubuntu (transfer нужно запускать из той папки, куда были скачаны tsulab.c и Makefile):

```bash
brew install --cask multipass
multipass launch --name lab3
multipass transfer tsulab.c lab3:/home/ubuntu/
multipass transfer Makefile lab3:/home/ubuntu/
multipass shell lab3
```

#### Далее внутри Ubuntu

Поставьте инструменты и заголовки ядра:

```bash
sudo apt update
sudo apt install -y build-essential linux-headers-$(uname -r)
```

Соберите (в той папке, где лежат файлы):

```bash
make
```

Должен появиться `tsulab.ko`.

Загрузите и проверьте:

```bash
sudo insmod tsulab.ko
sudo dmesg | tail
cat /proc/tsulab
```

В `dmesg` должна быть строка `Welcome to the Tomsk State University`, а `cat` должен показать, сколько секунд осталось до сессии.

Выгрузите и снова проверьте:

```bash
sudo rmmod tsulab
sudo dmesg | tail
ls /proc/tsulab
```

В `dmesg` должно появиться `Tomsk State University forever!`, а `ls` должен написать, что файла уже нет.

### Лабораторная 4

**Подготовка**

Скачайте файлы из папки lab4.

Установите Multipass на компьютер:

```bash
brew install --cask multipass
```

Проверьте установку:

```bash
multipass version
```

Создайте виртуальную машины с Ubuntu:

```bash
multipass launch 24.04 --name lab4 --cpus 2 --memory 2G --disk 10G
```

При первом запуске скачается образ (подождите несколько минут).

Проверьте, что машина работает:

```bash
multipass list
```

В колонке State должно быть написано Running. Имя lab4 можно выбрать любое, дальше везде подставляйте своё.

Подготовьте ВМ, один раз зайди в ВМ и поставьте инструменты сборки и заголовки ядра:

```bash
multipass shell lab4
sudo apt update
sudo apt install -y build-essential linux-headers-$(uname -r)
```

Выйти из ВМ можно командой `exit`. Если apt обновит ядро, перезапустите машину командой `multipass restart lab4`, чтобы запущенное ядро совпадало с заголовками.

Передайте файлы на ВМ: в терминале выполните:

```bash
multipass exec lab4 -- mkdir -p /home/ubuntu/lab4
multipass transfer tsulab.c lab4:/home/ubuntu/lab4/
multipass transfer Makefile lab4:/home/ubuntu/lab4/
```

Далее соберите:

```bash
multipass shell lab4
cd ~/lab4
make
ls
```

В списке должен появиться файл tsulab.ko. 

Если нужно собрать заново: `make clean && make`.

**Проверка**

Выполните проверку модуля, все команды в ВМ, в папке lab4.

#### Сценарий 1. Все работы выполняются до конца:

```bash
sudo dmesg -C
sudo insmod tsulab.ko
cat /proc/tsulab
sleep 25
cat /proc/tsulab
sudo rmmod tsulab
sudo dmesg
```

В конце должно быть done=<число работ> и cancelled=0. Сообщения `Welcome to the Tomsk State University` и `Tomsk State University forever!` должны стоять первой и последней строкой.

#### Сценарий 2. Отмена посреди работы:

```bash
sudo dmesg -C
sudo insmod tsulab.ko
sleep 3
sudo rmmod tsulab
sudo dmesg
```

В логе должны быть строки `cancelled after ...`, а в итоговой строке `done` и `cancelled` должны дать в сумме число работ.

#### Сценарий 3. Выгрузка сразу после загрузки:

```bash
sudo dmesg -C
sudo insmod tsulab.ko
sudo rmmod tsulab
sudo dmesg
```

Здесь должно быть done=0 и все работы отменены.

**Остановка и удаление ВМ**

Остановите машину, когда закончите:

```bash
multipass stop lab4
```

Если понадобится включить снова: `multipass start lab4`.

Полностью удалить:

```bash
multipass delete lab4
multipass purge
```
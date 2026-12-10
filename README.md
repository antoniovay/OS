# Лабораторные по OS

#### Мирошниченко Антон 932321

## Сборка и запуск

### Лабораторная 1

Откройте терминал в папке с lab1.c и введите:
```bash
cc -Wall -Wextra -pthread lab1.c -o lab1
./lab1
```

Результат работы с командой time:

<img width="344" height="169" alt="1" src="https://github.com/user-attachments/assets/91eb1962-c80b-42ac-94c5-414e6cb855c5" />

### Лабораторная 2

Откройте терминал в папке с lab1.c и введите:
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
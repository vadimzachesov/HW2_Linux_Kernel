# Linux Kernel 7.0.4 - Custom Syscall "vtop"



Репозиторий содержит полный исходный код ядра Linux ветки 7.0.4 с интегрированным кастомным системным вызовом "vtop".



## Описание

Системный вызов "vtop" (номер 600) транслирует виртуальный адрес в физический адрес для заданного процесса. Реализация осуществляет ручной программный обход таблиц страниц (Page Table Walk) в архитектуре x86_64.



## Структура добавленных файлов

* "vtop/vtop.c" - логика обхода таблиц страниц в ядре.

* "test_vtop.c" - пользовательская программа для тестирования вызова.

* "root/" - папка для генерации минимального образа "initramfs" с BusyBox.



## Сборка ядра



1. Установите необходимые зависимости (на примере Ubuntu):

```bash

sudo apt install build-essential libncurses-dev bison flex libssl-dev libelf-dev qemu-system-x86

```



2. Подготовьте конфигурацию (с отключением проверки ключей подписей):

```bash

make defconfig

scripts/config --disable SYSTEM_TRUSTED_KEYS

scripts/config --disable SYSTEM_REVOCATION_KEYS

scripts/config --set-str CONFIG_SYSTEM_TRUSTED_KEYS ""

```



3. Запустите компиляцию (займет время):

```bash

make -j$(nproc)

```



## Подготовка тестового окружения (initramfs)



Для запуска в QEMU используется минимальная файловая система на базе BusyBox:

1. Подготовьте структуру папок и скачайте статический BusyBox:
```bash
mkdir -p root/{bin,dev,proc,sys,etc}
wget [https://busybox.net/downloads/binaries/1.35.0-x86_64-linux-musl/busybox](https://busybox.net/downloads/binaries/1.35.0-x86_64-linux-musl/busybox) -O root/bin/busybox
chmod +x root/bin/busybox
cd root/bin && ln -s busybox sh && cd ../..
```

2. Скомпилируйте тестовую программу статически:
```bash
gcc -static test_vtop.c -o root/bin/vtop_test
```

3. Упакуйте `initramfs`:
```bash
cd root
find . | cpio -o -H newc | gzip > ../initramfs.cpio.gz
cd ..
```



## Запуск в QEMU



Запустите собранное ядро вместе с файловой системой:

```bash

qemu-system-x86_64 \

  -kernel arch/x86/boot/bzImage \

  -initrd initramfs.cpio.gz \

  -nographic \

  -append "console=ttyS0"

```



## Тестирование вызова



После загрузки системы и появления консоли `/ #` выполните:

```bash

./bin/vtop_test

```

Ожидаемый вывод - совпадение 12 младших бит (смещения внутри страницы) у выведенного виртуального и физического адресов.

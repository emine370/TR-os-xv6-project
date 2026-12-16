# SENG 305 Term Project: xv6

xv6 (MIT) çekirdeği üzerinde Task 1–4 çalışmaları. Her klasör kendi başına derlenip çalışan bir xv6 kopyasıdır.

!!!!! Repoyu clonelamadan önce şu komutu çalıştırın:
cd ~/<eski xv6 klasörü>
make clean
git checkout main
git pull

| Klasör | İçerik |
|---|---|
| `task1-part1/` | Task 1 Part I: `getreadcount()` sistem çağrısı, sayaç spinlock ile korunuyor |
| `task1-part2/` | Task 1 Part II: Part I + her sistem çağrısını `ad -> dönüş değeri` olarak yazdıran izleme |
| `task2-lottery/` | Task 2 Part I: Part I + piyango zamanlayıcı (`settickets`, `getpinfo`, `lotterytest`) |
| `ostep-projects/concurrency-xv6-threads/src/` | Task 3: kernel thread'ler (`clone()`, `join()`, `thread_create`, ticket lock) |
| `ostep-projects/vm-xv6-intro/src/` | Task 4: NULL pointer koruması, `mprotect()` / `munprotect()` |

> Part II izleme çıktısı Part I'in testini bozduğu için ayrı klasörde tutulur. Task 1 testleri `task1-part1` ile çalıştırılır.

## 1. Gereksinimler (Ubuntu / WSL)

```
sudo apt update
sudo apt install -y build-essential gcc-multilib qemu-system-x86 git perl gawk expect
```

Kontrol:

```
gcc --version
qemu-system-i386 --version
which perl gawk expect
```

`expect` kurulu değilse testler hata vermeden boş çıktı üretir. Bu yüzden önce onu kontrol edin.

## 2. Kodu alma

```
cd ~
git clone https://github.com/emine370/TR-os-xv6-project.git
cd TR-os-xv6-project
```

## 3. xv6'yı çalıştırma

```
cd ~/TR-os-xv6-project/task2-lottery
make qemu-nox
```

`$` istemi gelince xv6 kabuğu açıktır (`ls`, `cat`, `echo` denenebilir). Çıkış: `Ctrl+A`, sonra `X`.

## 4. Task 1 Part I testleri (getreadcount)

Testler Remzi'nin `ostep-projects` deposundaki test düzeneğiyle çalışır. Bu depodaki klasörler tek başına test çalıştırmaz.

```
cd ~
git clone https://github.com/remzi-arpacidusseau/ostep-projects
cd ostep-projects/initial-xv6
mkdir src
cp -r ~/TR-os-xv6-project/task1-part1/. src/
./test-getreadcount.sh
```

Beklenen çıktının sonu:

```
test 1: passed
test 2: passed
```

- Kodu değiştirdiyseniz `-s` bayrağını kullanmayın (`-s` yeniden derlemeyi atlar).
- Hata olursa farkı görmek için: `diff tests/1.out tests-out/1.out`
- Elle denemek için: `cd src && make -f Makefile.test qemu-nox`, xv6 içinde `test_1` yazın.
- Test 2 sayacın kilitle korunup korunmadığını sınar (iki işlemci, beklenen `200000`).

## 5. Task 1 Part II (sistem çağrısı izleme)

```
cd ~/TR-os-xv6-project/task1-part2
make qemu-nox
```

Açılışta `fork -> 2`, `exec -> 0`, `open -> 3`, `close -> 0`, `$write -> 1` gibi satırlar görülür. xv6'nın `printf`'i her karakteri ayrı `write` ile yazdığı için kabuğun çıktısıyla izleme satırları iç içe geçer.

## 6. Task 2 (lottery scheduler)

```
cd ~/TR-os-xv6-project/task2-lottery
make qemu-nox CPUS=1
```

xv6 içinde:

```
lotterytest
```

Program 30, 20 ve 10 biletli üç süreç başlatır ve 10 kez ölçüm yazdırır. Her satırda sırasıyla ölçüm numarası ve bu üç sürecin şimdiye kadar kazandığı zaman dilimi sayısı (`ticks`) vardır. Oran yaklaşık 3:2:1 olmalıdır. Örnek bir çalıştırmanın son satırı: `10 827 554 272`.

## 7. Task 3 (kernel threads)

```
cd ~/TR-os-xv6-project/ostep-projects/concurrency-xv6-threads/src
make qemu-nox
```

xv6 içinde:

```
threadtest
```

9 testte 12 kontrol yapılır; sonunda `threadtest: 12 passed, 0 failed` ve `ALL TESTS PASSED` görülmelidir. Test 3'teki kilitsiz sayaç her çalıştırmada farklı çıkar ve 200000'den küçüktür; bu beklenen davranıştır.

## 8. Task 4 (virtual memory)

```
cd ~/TR-os-xv6-project/ostep-projects/vm-xv6-intro/src
make qemu-nox
```

xv6 içinde:

```
nulltest
vmtest
```

`nulltest`, `trap 14 ... addr 0x0--kill proc` yazıp kapanır. `vmtest` sonunda `27 passed, 0 failed` ve `ALL TESTS PASSED` yazar. Aradaki `trap 14` satırları beklenen davranıştır.

## 9. Sık karşılaşılan sorunlar

- **Testler boş çıktı veriyor:** `expect` kurulu değildir (`sudo apt install expect`).
- **Eski derleme hatası:** `make clean` yapıp tekrar deneyin.
- **QEMU kapanmıyor:** `Ctrl+A`, sonra `X`. Arka planda kalmışsa `pkill qemu-system-i386`.
- **WSL'de dosyalar yavaş:** projeyi `/mnt/c/...` altında değil, `~` altında tutun.

// 1. HEADER & KONSTANTA GLOBAL
#include <algorithm>  // Untuk std::find() -> mencari ID buku di dalam vector pinjaman
#include <iostream>   // Untuk std::cin, std::cout, std::getline (input/output konsol)
#include <map>        // Untuk std::map -> struktur data pohon (key-value) yang otomatis terurut
#include <string>     // Untuk tipe data std::string
#include <vector>     // Untuk std::vector -> array dinamis untuk daftar pinjaman siswa

using namespace std;

// Aturan bisnis: batas maksimal buku yang boleh dipinjam 1 siswa secara bersamaan
const int MAKS_PINJAM = 2;

// 2. FUNGSI UTILITAS (INPUT SANITIZATION)
// Fungsi ini menangani seluruh pembacaan input dari user agar aman dari bug
// sisa newline (\n) dan spasi tidak sengaja di awal/akhir ketikan.
string baca(const string &perintah) {
    cout << perintah;
    string s;
    getline(cin, s);  // Membaca 1 baris penuh termasuk spasi hingga tombol Enter ditekan

    // Mencari indeks karakter pertama yang BUKAN spasi, tab, atau enter
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";  // Jika user hanya menekan Enter/spasi, kembalikan string kosong

    // Memotong (trim) spasi di depan dan di belakang teks, lalu mengembalikan hasil bersihnya
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// 3. STRUKTUR DATA & MODEL ENTITAS
// Entitas Buku: merepresentasikan 1 baris data di katalog perpustakaan
struct Buku {
    string noId, judul, pengarang, penerbit;
    string peminjam;  // Menyimpan noSiswa peminjam. Jika kosong (""), berarti buku tersedia.

    // Constructor: mengisi data buku saat objek dibuat.
    // Parameter 'p' punya nilai default "", sehingga buku baru otomatis berstatus tersedia.
    Buku(const string &id, const string &j, const string &pg, const string &pb,
         const string &p = "")
        : noId(id), judul(j), pengarang(pg), penerbit(pb), peminjam(p) {}

    // Single Source of Truth: status ketersediaan tidak disimpan di variabel terpisah,
    // melainkan dihitung langsung dari apakah 'peminjam' kosong atau tidak.
    bool tersedia() const { return peminjam.empty(); }
};

// Entitas Siswa: merepresentasikan pengguna yang sedang aktif login
struct Siswa {
    string noSiswa;
    vector<string> pinjaman;  // Menyimpan daftar noId buku yang sedang dipinjam siswa ini

    // Constructor: inisialisasi nomor induk siswa
    Siswa(const string &n) : noSiswa(n) {}

    // Cek aturan bisnis: mengembalikan true jika jumlah pinjaman sudah mencapai batas (2)
    bool kuotaPenuh() const { return (int)pinjaman.size() >= MAKS_PINJAM; }
};

// 4. LOGIKA UTAMA SISTEM (CONTROLLER & STATE MANAGER)
struct Perpustakaan {
    // Map menggunakan noId (string) sebagai key agar ID "01" tidak berubah jadi angka 1,
    // sekaligus membuat daftar buku otomatis terurut dan pencarian berjalan cepat O(log n).
    map<string, Buku> buku;
    Siswa siswa;

    // Constructor Perpustakaan: melakukan sinkronisasi data awal (bootstrapping)
    Perpustakaan(const vector<Buku> &daftar, const Siswa &s) : siswa(s) {
        for (const Buku &b : daftar) {
            buku.emplace(b.noId, b);  // Salin setiap buku ke dalam map katalog
            
            // Sinkronisasi relasi: jika di data buku tercatat peminjamnya adalah siswa ini,
            // masukkan otomatis ID buku tersebut ke daftar 'pinjaman' milik siswa.
            if (b.peminjam == siswa.noSiswa) siswa.pinjaman.push_back(b.noId);
        }
    }

    // FITUR 1 (Menu 'T'): Menampilkan seluruh isi katalog buku
    void tampilTabel() const {
        cout << "ID | JUDUL | PENGARANG | PENERBIT | TERSEDIA\n"
             << string(45, '-') << '\n';  // Mencetak garis pemisah sepanjang 45 karakter '-'
        
        // Iterasi map dari key terkecil ke terbesar ("01" -> "02" -> "03" -> "04")
        for (const auto &p : buku) {
            const Buku &b = p.second;  // p.first adalah key (noId), p.second adalah objek Buku
            cout << b.noId << " | " << b.judul << " | " << b.pengarang << " | "
                 << b.penerbit << " | " << b.tersedia() << '\n';  // Output bool: 1 = tersedia, 0 = dipinjam
        }
    }

    // FITUR 2 (Menu 'S'): Menampilkan status pinjaman siswa yang sedang aktif
    void tampilPinjaman() const {
        cout << "Nomor siswa " << siswa.noSiswa;
        if (siswa.pinjaman.empty()) {
            cout << " tidak sedang meminjam buku\n";
            return;
        }
        cout << " sedang meminjam buku ";
        for (size_t i = 0; i < siswa.pinjaman.size(); i++)
            cout << (i ? ", " : "") << siswa.pinjaman[i];  // Cetak koma pemisah mulai elemen ke-2
        cout << '\n';
    }

    // FITUR 3 (Menu 'P'): Transaksi peminjaman dengan 3 tahap validasi berurutan
    void pinjam() {
        // Validasi 1: Cek kuota siswa dulu sebelum repot-repot meminta input ID buku
        if (siswa.kuotaPenuh()) {
            cout << "Anda sudah meminjam " << MAKS_PINJAM
                 << " buku, tidak bisa meminjam lagi\n";
            return;
        }

        string id = baca("Tulis ID buku yang akan dipinjam: ");
        auto it = buku.find(id);  // Cari buku di map berdasarkan ID

        if (it == buku.end()) {
            // Validasi 2: ID buku tidak terdaftar di katalog
            cout << "Mohon maaf buku " << id << " tidak ada di dalam daftar\n";
        } else if (!it->second.tersedia()) {
            // Validasi 3: Buku ada, tapi sedang dipinjam (oleh siswa lain atau diri sendiri)
            cout << "Mohon maaf buku sedang dipinjam.\n";
        } else {
            // Transaksi valid: update kedua sisi (data buku dan data siswa) agar tetap sinkron
            it->second.peminjam = siswa.noSiswa;
            siswa.pinjaman.push_back(id);
            cout << "Siswa " << siswa.noSiswa << " telah berhasil meminjam buku " << id << '\n';
        }
    }

    // FITUR 4 (Menu 'K'): Transaksi pengembalian buku
    void kembalikan() {
        string id = baca("Tulis ID buku yang akan dikembalikan: ");
        
        // Validasi kepemilikan: pencarian hanya dilakukan di vector 'siswa.pinjaman',
        // sehingga siswa tidak bisa mengembalikan buku yang dipinjam siswa lain (misal buku "03").
        auto it = find(siswa.pinjaman.begin(), siswa.pinjaman.end(), id);
        if (it == siswa.pinjaman.end()) {
            cout << "Buku " << id << " tidak sedang Anda pinjam\n";
            return;
        }

        // Transaksi valid: hapus dari daftar pinjaman siswa & kosongkan status peminjam di katalog
        siswa.pinjaman.erase(it);
        buku.at(id).peminjam.clear();
        cout << "Siswa " << siswa.noSiswa << " telah berhasil mengembalikan buku " << id << '\n';
    }
};

// 5. ANTARMUKA MENU & TITIK MASUK PROGRAM (MAIN EVENT LOOP)
void tampilMenu() {
    cout << "\nPilihan menu:\n"
            "    1. Lihat tabel ('T')\n"
            "    2. Lihat pinjaman saya ('S')\n"
            "    3. Pinjam buku ('P')\n"
            "    4. Kembalikan buku ('K')\n"
            "    5. Keluar ('L')\n";
}

int main() {
    // Hardcoded initial state (skenario pengujian bawaan):
    // - Buku "01" tersedia
    // - Buku "02" dan "04" dipinjam oleh siswa "007" (membuat kuota "007" langsung penuh di awal)
    // - Buku "03" dipinjam oleh siswa lain ("010")
    vector<Buku> daftar = {
        Buku("01", "judul1", "pengarang1", "penerbit1"),
        Buku("02", "judul2", "pengarang2", "penerbit2", "007"),
        Buku("03", "judul3", "pengarang3", "penerbit3", "010"),
        Buku("04", "judul4", "pengarang4", "penerbit4", "007"),
    };

    // Memulai sesi perpustakaan sebagai siswa "007"
    Perpustakaan perpus(daftar, Siswa("007"));

    cout << "Selamat datang di perpustakaan sekolah!\n";
    bool jalan = true;  // Flag kontrol loop utama

    // Event loop: terus berputar selama user belum memilih 'L' dan stream input (cin) masih valid
    while (jalan && cin) {
        tampilMenu();
        string in = baca("Your input: ");
        cout << '\n';

        // Normalisasi input menu: hanya menerima tepat 1 karakter, dan mengubah huruf kecil ke kapital
        char pilihan = '?';
        if (in.size() == 1) {
            pilihan = in[0];
            if (pilihan >= 'a' && pilihan <= 'z') pilihan = pilihan - 'a' + 'A';
        }

        // Router menu: mengarahkan perintah ke method yang sesuai
        switch (pilihan) {
            case 'T': perpus.tampilTabel(); break;
            case 'S': perpus.tampilPinjaman(); break;
            case 'P': perpus.pinjam(); break;
            case 'K': perpus.kembalikan(); break;
            case 'L':
                cout << "Program ditutup\nTerima kasih\n";
                jalan = false;  // Menghentikan loop
                break;
            default:
                cout << "Input tidak ada di pilihan menu\n";
        }
    }
    return 0;
}
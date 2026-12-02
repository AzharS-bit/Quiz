// Library yang di pakai
#include <algorithm>  // find(): mencari elemen di dalam vector
#include <iostream>   // cin, cout, getline
#include <map>        // map: menyimpan buku berdasarkan ID
#include <string>     // string
#include <vector>     // vector: daftar ID buku yang dipinjam siswa

using namespace std;  // agar tidak perlu menulis std:: berulang kali

// Batas jumlah buku yang boleh dipinjam satu siswa.
const int MAKS_PINJAM = 2;

// Fungsi bantu input 
// Menampilkan pertanyaan, membaca satu baris input, lalu membuang
// spasi/tab di awal dan akhir. Contoh: "  02 " -> "02".
string baca(const string &perintah) {
    cout << perintah;
    string s;
    getline(cin, s);  // baca satu baris penuh (sampai Enter)

    // Posisi karakter pertama yang BUKAN spasi/tab/enter
    size_t a = s.find_first_not_of(" \t\r\n");

    // npos = tidak ditemukan -> input kosong atau hanya spasi
    if (a == string::npos) return "";

    // Ambil teks dari karakter pertama sampai karakter terakhir yang bukan spasi
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// Class Buku: data satu buku 
class Buku {
public:
    string noId, judul, pengarang, penerbit;
    string peminjam;  // kosong = tersedia, selain itu = nomor siswa peminjam

    // Konstruktor. Parameter terakhir (p) punya nilai default "",
    // jadi buku baru otomatis tersedia kecuali peminjamnya diisi.
    // "const string &" supaya string tidak disalin.
    Buku(const string &id, const string &j, const string &pg, const string &pb,
         const string &p = "")
        : noId(id), judul(j), pengarang(pg), penerbit(pb), peminjam(p) {}

    // Status dihitung dari peminjam (tidak ada variabel status terpisah),
    // sehingga status dan peminjam tidak mungkin saling bertentangan.
    // "const" = method ini tidak mengubah data.
    bool tersedia() const { return peminjam.empty(); }
};

// Class Siswa: data satu siswa
class Siswa {
public:
    string noSiswa;
    vector<string> pinjaman;  // ID buku yang sedang dipinjam siswa ini

    Siswa(const string &n) : noSiswa(n) {}

    // true jika siswa sudah meminjam sebanyak batas (2 buku).
    // (int) mengubah size() agar tipenya sama dengan MAKS_PINJAM.
    bool kuotaPenuh() const { return (int)pinjaman.size() >= MAKS_PINJAM; }
};

// Class Perpustakaan: menyimpan data dan semua fitur menu 
class Perpustakaan {
private:  // hanya bisa diubah lewat method di dalam class ini
    map<string, Buku> buku;  // kunci = ID buku (string agar "01" tidak jadi 1)
    Siswa siswa;             // siswa yang sedang memakai program

public:
    // Konstruktor: memasukkan semua buku ke map dan menyinkronkan daftar pinjaman siswa dengan data peminjam di setiap buku.
    Perpustakaan(const vector<Buku> &daftar, const Siswa &s) : siswa(s) {
        for (const Buku &b : daftar) {
            buku.emplace(b.noId, b);  // masukkan ke map dengan ID sebagai kunci
            // Jika buku ini dipinjam siswa kita, catat di daftar pinjamannya
            if (b.peminjam == siswa.noSiswa) siswa.pinjaman.push_back(b.noId);
        }
    }

    // Menu T: tampilkan semua buku dalam bentuk tabel.
    void tampilTabel() const {
        cout << "ID | JUDUL | PENGARANG | PENERBIT | TERSEDIA\n"
             << string(45, '-') << '\n';  // garis pemisah 45 karakter '-'
        // map terurut menurut kunci, jadi tampil 01, 02, 03, 04
        for (const auto &p : buku) {
            const Buku &b = p.second;  // p.first = ID, p.second = objek Buku
            cout << b.noId << " | " << b.judul << " | " << b.pengarang << " | "
                 << b.penerbit << " | " << b.tersedia() << '\n';  // bool tercetak 1/0
        }
    }

    // Menu S: tampilkan identitas siswa dan buku yang sedang dipinjam.
    void tampilPinjaman() const {
        cout << "Nomor siswa " << siswa.noSiswa;
        if (siswa.pinjaman.empty()) {
            cout << " tidak sedang meminjam buku\n";
            return;
        }
        cout << " sedang meminjam buku ";
        for (size_t i = 0; i < siswa.pinjaman.size(); i++)
            cout << (i ? ", " : "") << siswa.pinjaman[i];  // koma kecuali elemen pertama
        cout << '\n';
    }

    // Menu P: pinjam buku. Ada 3 pengecekan berurutan sebelum berhasil.
    void pinjam() {
        // Cek 1: kuota penuh -> tolak tanpa menanyakan ID
        if (siswa.kuotaPenuh()) {
            cout << "Anda sudah meminjam " << MAKS_PINJAM
                 << " buku, tidak bisa meminjam lagi\n";
            return;
        }
        string id = baca("Tulis ID buku yang akan dipinjam: ");
        auto it = buku.find(id);  // it menunjuk elemen map, atau end() jika tidak ada

        if (it == buku.end()) {
            // Cek 2: ID tidak ada di daftar
            cout << "Mohon maaf buku " << id << " tidak ada di dalam daftar\n";
        } else if (!it->second.tersedia()) {
            // Cek 3: buku ada tetapi sedang dipinjam
            cout << "Mohon maaf buku sedang dipinjam.\n";
        } else {
            // Lolos semua: ubah status buku DAN catat di daftar pinjaman siswa
            it->second.peminjam = siswa.noSiswa;
            siswa.pinjaman.push_back(id);
            cout << "Siswa " << siswa.noSiswa << " telah berhasil meminjam buku " << id << '\n';
        }
    }

    // Menu K: kembalikan buku. Hanya buku yang sedang dipinjam siswa yang valid.
    void kembalikan() {
        string id = baca("Tulis ID buku yang akan dikembalikan: ");
        // Cari ID di daftar pinjaman siswa (cukup satu kali pencarian)
        auto it = find(siswa.pinjaman.begin(), siswa.pinjaman.end(), id);
        if (it == siswa.pinjaman.end()) {
            cout << "Buku " << id << " tidak sedang Anda pinjam\n";
            return;
        }
        siswa.pinjaman.erase(it);          // menghapus dari daftar pinjaman 
        buku.at(id).peminjam.clear();      // kosongkan peminjam -> buku tersedia lagi
        cout << "Siswa " << siswa.noSiswa << " telah berhasil mengembalikan buku " << id << '\n';
    }
};

// Tampilan menu 
// seluruh menu dicetak dengan satu cout.
void tampilMenu() {
    cout << "\nPilihan menu:\n"
            "    1. Lihat tabel ('T')\n"
            "    2. Lihat pinjaman saya ('S')\n"
            "    3. Pinjam buku ('P')\n"
            "    4. Kembalikan buku ('K')\n"
            "    5. Keluar ('L')\n";
}

//  Program utama 
int main() {
    // Data awal sesuai skenario: siswa 007 meminjam buku 02 dan 04,
    // buku 03 dipinjam siswa lain (010), buku 01 tersedia.
    vector<Buku> daftar = {
        Buku("01", "judul1", "pengarang1", "penerbit1"),
        Buku("02", "judul2", "pengarang2", "penerbit2", "007"),
        Buku("03", "judul3", "pengarang3", "penerbit3", "010"),
        Buku("04", "judul4", "pengarang4", "penerbit4", "007"),
    };
    Perpustakaan perpus(daftar, Siswa("007"));

    cout << "Selamat datang di perpustakaan sekolah!\n";
    bool jalan = true;  // diubah menjadi false saat siswa memilih keluar (L)

    // Ulangi menu sampai keluar, atau sampai input habis 
    while (jalan && cin) {
        tampilMenu();
        string in = baca("Your input: ");
        cout << '\n';

        // Ubah huruf kecil menjadi huruf besar .
        // c - 'a' + 'A' menggeser huruf kecil ke huruf besar yang sesuai.
        char pilihan = '?';  // '?' = tidak valid (default)
        if (in.size() == 1) {  // menu hanya menerima tepat satu karakter
            pilihan = in[0];
            if (pilihan >= 'a' && pilihan <= 'z') pilihan = pilihan - 'a' + 'A';
        }

        // Jalankan fitur sesuai pilihan
        switch (pilihan) {
            case 'T': perpus.tampilTabel(); break;
            case 'S': perpus.tampilPinjaman(); break;
            case 'P': perpus.pinjam(); break;
            case 'K': perpus.kembalikan(); break;
            case 'L':
                cout << "Program ditutup\nTerima kasih\n";
                jalan = false;  // loop berhenti
                break;
            default:  // semua input selain T/S/P/K/L
                cout << "Input tidak ada di pilihan menu\n";
        }
    }
    return 0;
}
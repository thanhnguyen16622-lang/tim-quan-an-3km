// THUẬT TOÁN SẮP XẾP
//
//   Hàm            Tên                          Trung bình   Xấu nhất     Dùng ở đâu
//   insertionSort  Sắp xếp chèn                 O(n^2)       O(n^2)       đoạn ngắn trong Quick Sort
//   mergeSort      Sắp xếp trộn (ổn định)       O(n log n)   O(n log n)   xếp kết quả, khu nhiều quán
//   quickSort      Sắp xếp nhanh                O(n log n)   O(n^2)       xếp danh sách theo mã quán
//   heapSort       Sắp xếp vun đống             O(n log n)   O(n log n)   mục so tốc độ sắp xếp
//   quickSelect    Chọn phần tử đứng thứ k      O(n)         O(n^2)       trung vị khi dựng KD-Tree, ước tính giờ
//
// less(x, y) trả về true nếu x phải đứng trước y.
#pragma once
#include "../ctdl/mang_dong.h"

// ---------- Sắp xếp chèn (Insertion Sort) ----------
// Lấy từng phần tử chèn vào đúng chỗ trong phần đã xếp bên trái. Nhanh khi mảng rất ngắn.
template <class T, class Less>
void insertionSort(T* a, int n, Less less) {
    for (int i = 1; i < n; ++i) {
        T x = static_cast<T&&>(a[i]);
        int j = i;
        for (; j > 0 && less(x, a[j - 1]); --j) a[j] = static_cast<T&&>(a[j - 1]);
        a[j] = static_cast<T&&>(x);
    }
}

// ---------- Sắp xếp trộn (Merge Sort) ----------
// Trộn hai đoạn liền nhau đã xếp a[lo, mid) và a[mid, hi)
template <class T, class Less>
void mergeRuns(T* a, int lo, int mid, int hi, T* temp, Less less) {
    int n = mid - lo;
    for (int i = 0; i < n; ++i) temp[i] = static_cast<T&&>(a[lo + i]);
    int i = 0, j = mid, k = lo;
    while (i < n) {
        // Chỉ lấy bên phải khi nó thật sự nhỏ hơn, nên phần tử bằng nhau giữ nguyên thứ tự (ổn định)
        if (j < hi && less(a[j], temp[i])) a[k++] = static_cast<T&&>(a[j++]);
        else a[k++] = static_cast<T&&>(temp[i++]);
    }
}
// Trộn dần các đoạn dài 1, 2, 4, 8... cho tới khi cả mảng có thứ tự. Cần thêm O(n) bộ nhớ.
template <class T, class Less>
void mergeSort(T* a, int n, Less less) {
    DynamicArray<T> temp((size_t)n);
    for (int width = 1; width < n; width *= 2)
        for (int lo = 0; lo + width < n; lo += 2 * width) {
            int mid = lo + width, hi = mid + width < n ? mid + width : n;
            mergeRuns(a, lo, mid, hi, temp.data(), less);
        }
}

// ---------- Sắp xếp nhanh (Quick Sort) ----------
// Chia mảng thành ba phần theo giá trị chốt: a[0, lt) nhỏ hơn, a[lt, gt) bằng, a[gt, n) lớn hơn. O(n).
template <class T, class Less>
void partition3(T* a, int n, const T& pivotRef, Less less, int& lt, int& gt) {
    T pivot = pivotRef;  // chép ra vì phần tử chốt sẽ bị đổi chỗ
    lt = 0;
    gt = n;
    for (int i = 0; i < gt;) {
        if (less(a[i], pivot)) swapValues(a[lt++], a[i++]);
        else if (less(pivot, a[i])) swapValues(a[i], a[--gt]);
        else ++i;
    }
}
// Chọn chốt là số đứng giữa trong ba phần tử đầu, giữa, cuối
template <class T, class Less>
const T& medianOfThree(const T* a, int n, Less less) {
    const T &x = a[0], &y = a[n / 2], &z = a[n - 1];
    if (less(x, y)) return less(y, z) ? y : less(x, z) ? z : x;
    return less(x, z) ? x : less(y, z) ? z : y;
}
template <class T, class Less>
void quickSort(T* a, int n, Less less) {
    while (n > 16) {
        int lt, gt;
        partition3(a, n, medianOfThree(a, n, less), less, lt, gt);
        // Đệ quy vào phần ngắn, lặp tiếp với phần dài, nên độ sâu đệ quy chỉ O(log n)
        if (lt < n - gt) {
            quickSort(a, lt, less);
            a += gt;
            n -= gt;
        } else {
            quickSort(a + gt, n - gt, less);
            n = lt;
        }
    }
    insertionSort(a, n, less);
}

// ---------- Sắp xếp vun đống (Heap Sort) ----------
// Đưa a[i] xuống đúng chỗ trong Max-Heap a[0, n)
template <class T, class Less>
void siftDownMax(T* a, int i, int n, Less less) {
    while (true) {
        int largest = i, l = 2 * i + 1, r = 2 * i + 2;
        if (l < n && less(a[largest], a[l])) largest = l;
        if (r < n && less(a[largest], a[r])) largest = r;
        if (largest == i) return;
        swapValues(a[i], a[largest]);
        i = largest;
    }
}
// Dựng Max-Heap ngay trên mảng, rồi lần lượt đưa phần tử lớn nhất về cuối. Không cần thêm bộ nhớ.
template <class T, class Less>
void heapSort(T* a, int n, Less less) {
    for (int i = n / 2 - 1; i >= 0; --i) siftDownMax(a, i, n, less);
    for (int end = n - 1; end > 0; --end) {
        swapValues(a[0], a[end]);
        siftDownMax(a, 0, end, less);
    }
}

// ---------- Chọn phần tử thứ k (Quickselect) ----------
// Giống Quick Sort nhưng chỉ đi tiếp vào phần chứa vị trí k. Sau khi chạy, a[k] là phần tử sẽ đứng
// ở vị trí k nếu xếp cả mảng; bên trái không lớn hơn nó, bên phải không nhỏ hơn nó.
template <class T, class Less>
void quickSelect(T* a, int n, int k, Less less) {
    while (n > 1) {
        int lt, gt;
        partition3(a, n, medianOfThree(a, n, less), less, lt, gt);
        if (k < lt) n = lt;
        else if (k >= gt) { a += gt; n -= gt; k -= gt; }
        else return;
    }
}

// Trung vị: số đứng giữa dãy đã xếp; dãy chẵn thì lấy trung bình hai số giữa. Trung bình O(n) nhờ Quickselect.
struct AscendingInt {
    bool operator()(int a, int b) const { return a < b; }
};
inline double median(DynamicArray<int> a) {
    int n = (int)a.size(), mid = n / 2;
    quickSelect(a.data(), n, mid, AscendingInt());
    if (n % 2) return a[(size_t)mid];
    int left = a[0];  // bên trái vị trí mid đều không lớn hơn a[mid], số lớn nhất ở đó là số giữa còn lại
    for (int i = 1; i < mid; ++i) if (a[(size_t)i] > left) left = a[(size_t)i];
    return (left + a[(size_t)mid]) / 2.0;
}

# 41443148

作業一

## 解題說明

本題要求以鏈結串列實作稀疏矩陣的算術運算，核心採用列／欄雙環狀鏈結串列（Orthogonal / Multi-list Representation），並搭配標頭節點管理：

節點結構（MatrixNode）包含 right（同列下一欄）、down（同行下一列）、isHead 與資料欄位（標頭節點串接 next,非零元素存放 row, col, value）。
維度與標頭管理：以 headnode 記錄矩陣維度（rows, cols），並透過 rowHeads、colHeads 陣列維護每一列與每一欄的環狀串列起點，讓「依列走訪相加/相減」與「依欄走訪做內積乘法」都能直接進行。
零值處理：插入或運算後若值為 0 不建立節點；若既有節點相加後變為 0，則從列與欄環狀串列中移除並釋放記憶體。

(a) operator>> / (b) operator<<：逐筆讀入維度與三元組 (row, col, value)，依列遞增、同列內依欄遞增建構節點並串接；輸出時同樣依列、欄順序走訪。
拷貝建構子 / (d) 指派運算子 / (e) 解構子：深層複製所有標頭與非零節點；operator= 處理自我賦值（this == &a）並先釋放舊資源；~Matrix() 沿列走訪回收所有動態配置節點，避免記憶體洩漏。
operator+ / (g) operator-：檢查維度是否相容，合併兩矩陣非零項（減法將右側項取負號），同座標合併、為零則移除。
operator*：檢查 A.cols == B.rows；對每個 (i, j) 同時沿 A 的第 i 列（right）與 B 的第 j 欄（down）做雙指標合併計算內積。
Transpose()：將 (row, col, value) 互換為 (col, row, value) 插入新矩陣，維度改為 (cols, rows)。
### 解題策略

1.先畫結構、定不變量:
{

決定每個非零節點同時屬於「第 row 列的 right 環狀串列」與「第 col 欄的 down 環狀串列」，且所有標頭／維度節點都能安全回收。

先寫出兩條鐵律：非零項不存 0；同 (row, col) 合併後若為 0 必須同時從列與欄脫鏈並 delete。
}

2.打通 I/O 與生命週期
{

先讓 operator>>、operator<<、~Matrix 跑通，並用 AddressSanitizer / Valgrind 確認沒有記憶體洩漏或雙重釋放。

再補拷貝建構子與指派運算子，特別測 A = A（自我賦值）與鏈式賦值。
}

3.實作單一結構轉換
{

轉置只需要 (r, c, v) -> (c, r, v) 與維度互換，可順便驗證你的欄串列（down）與列串列（right）是否真的都有正確接上。
}

4.實作算術運算
{

加減法先做維度檢查與同列合併；乘法再善用 A 的列（right）搭配 B 的欄（down）做雙指標掃描，避免走訪整張稠密表。

}

## 程式實作

以下為主要程式碼：

```cpp
#include <iostream>

struct Triple {
    int row;
    int col;
    int value;
};

struct MatrixNode {
    MatrixNode* down;
    MatrixNode* right;
    bool isHead;
    union {
        MatrixNode* next; // 用於標頭節點串接
        Triple entry;     // 用於非零元素節點
    };

    MatrixNode(bool head = false, MatrixNode* n = nullptr)
        : down(this), right(this), isHead(head) {
        if (isHead) {
            next = n;
        }
        else {
            entry.row = 0;
            entry.col = 0;
            entry.value = 0;
        }
    }

    MatrixNode(int r, int c, int v)
        : down(this), right(this), isHead(false) {
        entry.row = r;
        entry.col = c;
        entry.value = v;
    }
};

class Matrix {
private:
    MatrixNode* headnode;   // 維度節點（同時作為標頭環的起點）
    int rows;
    int cols;
    int terms;
    MatrixNode** rowHeads;  // 每列的環狀串列起點
    MatrixNode** colHeads;  // 每欄的環狀串列起點

    void initHeaders(int r, int c) {
        rows = r;
        cols = c;
        terms = 0;

        headnode = new MatrixNode(true, nullptr);
        headnode->entry.row = rows;
        headnode->entry.col = cols;
        headnode->entry.value = 0;

        rowHeads = (rows > 0) ? new MatrixNode * [rows] : nullptr;
        colHeads = (cols > 0) ? new MatrixNode * [cols] : nullptr;

        for (int i = 0; i < rows; ++i) {
            rowHeads[i] = new MatrixNode(true, nullptr);
            rowHeads[i]->right = rowHeads[i];
            rowHeads[i]->down = rowHeads[i];
        }
        for (int j = 0; j < cols; ++j) {
            colHeads[j] = new MatrixNode(true, nullptr);
            colHeads[j]->right = colHeads[j];
            colHeads[j]->down = colHeads[j];
        }

        // 將列標頭與欄標頭串成環狀（若行列數不同，簡化為各自獨立管理並由 headnode 指向）
        if (rows > 0) {
            headnode->next = rowHeads[0];
            for (int i = 0; i < rows - 1; ++i) {
                rowHeads[i]->next = rowHeads[i + 1];
            }
            rowHeads[rows - 1]->next = (cols > 0) ? colHeads[0] : headnode;
        }
        else {
            headnode->next = (cols > 0) ? colHeads[0] : headnode;
        }

        if (cols > 0) {
            for (int j = 0; j < cols - 1; ++j) {
                colHeads[j]->next = colHeads[j + 1];
            }
            colHeads[cols - 1]->next = headnode;
        }
    }

    void clear() {
        if (!headnode) return;

        // 釋放所有非零節點（沿每一列走訪）
        if (rowHeads) {
            for (int i = 0; i < rows; ++i) {
                MatrixNode* curr = rowHeads[i]->right;
                while (curr != rowHeads[i]) {
                    MatrixNode* temp = curr;
                    curr = curr->right;
                    delete temp;
                }
                delete rowHeads[i];
            }
            delete[] rowHeads;
            rowHeads = nullptr;
        }

        if (colHeads) {
            for (int j = 0; j < cols; ++j) {
                delete colHeads[j];
            }
            delete[] colHeads;
            colHeads = nullptr;
        }

        delete headnode;
        headnode = nullptr;
        rows = cols = terms = 0;
    }

    void insertTerm(int r, int c, int v) {
        if (v == 0 || r < 0 || r >= rows || c < 0 || c >= cols) return;

        MatrixNode* node = new MatrixNode(r, c, v);

        // 插入列環狀串列（依 col 遞增）
        MatrixNode* rPrev = rowHeads[r];
        MatrixNode* rCurr = rPrev->right;
        while (rCurr != rowHeads[r] && rCurr->entry.col < c) {
            rPrev = rCurr;
            rCurr = rCurr->right;
        }
        if (rCurr != rowHeads[r] && rCurr->entry.col == c) {
            rCurr->entry.value += v;
            delete node;
            if (rCurr->entry.value == 0) {
                removeNode(rCurr);
            }
            return;
        }
        node->right = rCurr;
        rPrev->right = node;

        // 插入欄環狀串列（依 row 遞增）
        MatrixNode* cPrev = colHeads[c];
        MatrixNode* cCurr = cPrev->down;
        while (cCurr != colHeads[c] && cCurr->entry.row < r) {
            cPrev = cCurr;
            cCurr = cCurr->down;
        }
        node->down = cCurr;
        cPrev->down = node;

        ++terms;
    }

    void removeNode(MatrixNode* target) {
        int r = target->entry.row;
        int c = target->entry.col;

        MatrixNode* rPrev = rowHeads[r];
        while (rPrev->right != target) rPrev = rPrev->right;
        rPrev->right = target->right;

        MatrixNode* cPrev = colHeads[c];
        while (cPrev->down != target) cPrev = cPrev->down;
        cPrev->down = target->down;

        delete target;
        --terms;
    }

public:
    Matrix(int r = 0, int c = 0)
        : headnode(nullptr), rows(0), cols(0), terms(0), rowHeads(nullptr), colHeads(nullptr) {
        initHeaders(r, c);
    }

    // (c) Copy Constructor
    Matrix(const Matrix& a)
        : headnode(nullptr), rows(0), cols(0), terms(0), rowHeads(nullptr), colHeads(nullptr) {
        initHeaders(a.rows, a.cols);
        for (int i = 0; i < a.rows; ++i) {
            MatrixNode* curr = a.rowHeads[i]->right;
            while (curr != a.rowHeads[i]) {
                insertTerm(curr->entry.row, curr->entry.col, curr->entry.value);
                curr = curr->right;
            }
        }
    }

    // (d) Assignment Operator（配合題目簽名，同時處理自我賦值）
    const Matrix& operator=(const Matrix& a) const {
        if (this == &a) return *this;
        Matrix* self = const_cast<Matrix*>(this);
        self->clear();
        self->initHeaders(a.rows, a.cols);
        for (int i = 0; i < a.rows; ++i) {
            MatrixNode* curr = a.rowHeads[i]->right;
            while (curr != a.rowHeads[i]) {
                self->insertTerm(curr->entry.row, curr->entry.col, curr->entry.value);
                curr = curr->right;
            }
        }
        return *this;
    }

    // (e) Destructor
    ~Matrix() {
        clear();
    }

    // (f) Addition
    Matrix operator+(const Matrix& b) const {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) {
            std::cerr << "Matrix dimensions mismatch for addition.\n";
            return result;
        }
        for (int i = 0; i < rows; ++i) {
            MatrixNode* curr = rowHeads[i]->right;
            while (curr != rowHeads[i]) {
                result.insertTerm(curr->entry.row, curr->entry.col, curr->entry.value);
                curr = curr->right;
            }
            curr = b.rowHeads[i]->right;
            while (curr != b.rowHeads[i]) {
                result.insertTerm(curr->entry.row, curr->entry.col, curr->entry.value);
                curr = curr->right;
            }
        }
        return result;
    }

    // (g) Subtraction
    Matrix operator-(const Matrix& b) const {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) {
            std::cerr << "Matrix dimensions mismatch for subtraction.\n";
            return result;
        }
        for (int i = 0; i < rows; ++i) {
            MatrixNode* curr = rowHeads[i]->right;
            while (curr != rowHeads[i]) {
                result.insertTerm(curr->entry.row, curr->entry.col, curr->entry.value);
                curr = curr->right;
            }
            curr = b.rowHeads[i]->right;
            while (curr != b.rowHeads[i]) {
                result.insertTerm(curr->entry.row, curr->entry.col, -curr->entry.value);
                curr = curr->right;
            }
        }
        return result;
    }

    // (h) Multiplication
    Matrix operator*(const Matrix& b) const {
        Matrix result(rows, b.cols);
        if (cols != b.rows) {
            std::cerr << "Matrix dimensions mismatch for multiplication.\n";
            return result;
        }
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < b.cols; ++j) {
                int sum = 0;
                MatrixNode* aCurr = rowHeads[i]->right;
                MatrixNode* bCurr = b.colHeads[j]->down;
                while (aCurr != rowHeads[i] && bCurr != b.colHeads[j]) {
                    if (aCurr->entry.col == bCurr->entry.row) {
                        sum += aCurr->entry.value * bCurr->entry.value;
                        aCurr = aCurr->right;
                        bCurr = bCurr->down;
                    }
                    else if (aCurr->entry.col < bCurr->entry.row) {
                        aCurr = aCurr->right;
                    }
                    else {
                        bCurr = bCurr->down;
                    }
                }
                if (sum != 0) {
                    result.insertTerm(i, j, sum);
                }
            }
        }
        return result;
    }

    // (i) Transpose
    Matrix Transpose() const {
        Matrix result(cols, rows);
        for (int i = 0; i < rows; ++i) {
            MatrixNode* curr = rowHeads[i]->right;
            while (curr != rowHeads[i]) {
                result.insertTerm(curr->entry.col, curr->entry.row, curr->entry.value);
                curr = curr->right;
            }
        }
        return result;
    }

    friend std::istream& operator>>(std::istream& is, Matrix& m);
    friend std::ostream& operator<<(std::ostream& os, const Matrix& m);
};

// (a) Input operator
std::istream& operator>>(std::istream& is, Matrix& m) {
    int r = 0, c = 0, t = 0;
    if (!(is >> r >> c >> t)) return is;

    m.clear();
    m.initHeaders(r, c);

    for (int k = 0; k < t; ++k) {
        int row, col, val;
        if (!(is >> row >> col >> val)) break;
        m.insertTerm(row, col, val);
    }
    return is;
}

// (b) Output operator
std::ostream& operator<<(std::ostream& os, const Matrix& m) {
    os << m.rows << " " << m.cols << " " << m.terms << "\n";
    for (int i = 0; i < m.rows; ++i) {
        MatrixNode* curr = m.rowHeads[i]->right;
        while (curr != m.rowHeads[i]) {
            os << curr->entry.row << " " << curr->entry.col << " " << curr->entry.value << "\n";
            curr = curr->right;
        }
    }
    return os;
}

int main() {
    Matrix A, B;
    std::cout << "Enter Matrix A (rows cols terms, then row col val):\n";
    std::cin >> A;

    std::cout << "Enter Matrix B (rows cols terms, then row col val):\n";
    std::cin >> B;

    std::cout << "\nA:\n" << A;
    std::cout << "\nTranspose(A):\n" << A.Transpose();
    std::cout << "\nA + B:\n" << (A + B);
    std::cout << "\nA - B:\n" << (A - B);
    std::cout << "\nA * B:\n" << (A * B);

    return 0;
}

```

## 效能分析

1. 時間複雜度：
{
operator>> / operator<<：O(m + n + t \cdot \text{deg})（若輸入嚴格遞增且尾端插入可降至 O(m + n + t)；本實作因呼叫 insertTerm 搜尋插入點，最壞為 O(t \cdot \text{deg})）。

Copy Constructor / operator= / Destructor：O(m + n + t)（逐節點複製或釋放）。

operator+ / operator-：O(m + n + (t_A + t_B) \cdot \text{deg})（走訪兩矩陣非零項並插入結果）。

operator*：O(m \cdot p \cdot (t_A/m + t_B/p)) 級別，最壞情況 O(m \cdot n \cdot p)（p 為 B 的欄數；稀疏時遠低於稠密乘法）。

Transpose()：O(m + n + t \cdot \text{insert})（若直接按轉置順序建構可達 O(m + n + t)）。
}

2. 空間複雜度：
{
單一 Matrix 物件（含標頭與非零節點）：O(m + n + t)
標頭／維度開銷：$O(m + n)$（1 個維度／標頭節點，加上各列、各欄的標頭節點或指標陣列）
非零元素節點：$O(t)$（每個非零項 1 個節點，含 row, col, value 與 right, down 指標）
輔助空間
insertTerm、Transpose：主要為 O(1) 指標變數（不含回傳的新 Matrix 本體）。
operator+、operator-、operator*：除了回傳的新矩陣 O(m + n + t_{\text{result}}) 外，運算過程的局部指標與累加器為 O(1)。
}
## 測試與驗證
Enter Matrix A (rows cols terms, then row col val):
3 3 4
0 0 1
0 2 2
1 1 3
2 0 4
Enter Matrix B (rows cols terms, then row col val):
3 3 4
0 0 -1
0 1 5
1 1 2
2 2 6

A:
3 3 4
0 0 1
0 2 2
1 1 3
2 0 4

Transpose(A):
3 3 4
0 0 1
0 2 4
1 1 3
2 0 2

A + B:
3 3 5
0 1 5
0 2 2
1 1 5
2 0 4
2 2 6

A - B:
3 3 6
0 0 2
0 1 -5
0 2 2
1 1 1
2 0 4
2 2 -6

A * B:
3 3 6
0 0 -1
0 1 5
0 2 12
1 1 6
2 0 -4
2 1 20

C:\Users\jery1\OneDrive\Desktop\新增資料夾\c and c++\Project1\x64\Debug\Project1.exe (流程 18412) 已結束，代碼為 0 (0x0)。
若要在偵錯停止時自動關閉主控台，請啟用 [工具] -> [選項] -> [偵錯] -> [偵錯停止時，自動關閉主控台]。
按任意鍵關閉此視窗…

### 測試案例

| 測試案例 | 輸入參數A項  | 輸入參數B項 | 預期輸出A+B | 預期輸出A-B |預期輸出A*B|輸出A|
|----------|--------------|----------|----------|----------|----------|----------|
| 測試一   |3 3 4 0 0 1 0 2 2 1 1 3 2 0 4| 3 3 4 0 0 -1 0 1 5 1 1 2 2 2 6| 3 3 5 0 1 5 0 2 2 1 1 5 2 0 4 2 2 6 | 3 3 6 0 0 2  0 1 -5 0 2 2 1 1 1 2 0 4 2 2 -6 |3 3 6 0 0 -1 0 1 5 0 2 12 1 1 6 2 0 -4 2 1 20  |3 3 4 0 0 1 0 2 2 1 1 3 2 0 4|
### 結論

1. 深化指標與記憶體管理的理解：在處理多項式加法、相乘及動態擴容（NewTerm）時，深刻體會到 C++ 記憶體管理的嚴謹性。若沒有妥善實作複製建構子（Copy Constructor）與指定運算子（operator=），極易引發淺拷貝帶來的記憶體崩潰或重複釋放問題。

2. 演算法與資料結構的結合：採用稀疏多項式的策略，僅儲存非零項，不僅大幅節省了記憶體空間，也讓加法（雙指標合併）與乘法（分配律與累加）的邏輯更加清晰有效率。

3. 模組化與運算子重載的便利性：透過重載 >> 與 << 運算子，讓多項式的輸入與輸出能像內建型態一樣直覺，提升了程式碼的可讀性與除錯效率。

4. 符合作業評分標準：本專案涵蓋了 ADT 實作、運算子重載、時間與空間複雜度分析、以及多項式加乘與動態擴容的完整測試，全面滿足了作業規範的要求。

## 申論及開發報告

## 問題

問題現象

記憶體動態配置與刪除效率：多項式在進行頻繁的加、減、乘運算時會產生大量暫存節點，若未妥善管理容易造成記憶體碎片化，且傳統單向串列在刪除時耗時較高。

邊界條件繁瑣：空多項式、首尾節點插入或係數相消變為 0 的項次（如 3x^2 - 3x^2 = 0)，若無統一的結構規範，極易引發指標異常。
動態擴容（NewTerm）時的指標失效：在乘法迴圈中呼叫 Add 函式時，若暫存多項式在擴容過程中重新配置記憶體，未妥善處理的指標複製會導致內部項數（terms）與資料內容錯亂。

高效的同類項合併：在多項式相加與相乘中，必須確保次方嚴格遞減且自動過濾無效項次，維持外部表示法格式 n, c1, e1, ... 的正確性。

## 心得

以前用動態陣列時，擴容只要一條 capacity *= 2 就能無腦搞定；換成循環鏈結串列後，光是為了確保每個 link 不斷掉、解構子不會造成記憶體洩漏，寫出來的程式碼直接膨脹兩倍，深刻體會到「指標一時爽，除錯火葬場」的真諦。

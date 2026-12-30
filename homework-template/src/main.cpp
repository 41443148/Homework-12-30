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

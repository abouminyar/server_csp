// =====================================================================
// حل المشكلة بوصفها مسألة إرضاء قيود (CSP) باستخدام:
//   1) البحث التراجعي العادي (Naive Backtracking)
//   2) البحث التراجعي مع MRV و Forward Checking
// تُقرأ المسألة من ملف نصي (انظر الدالة loadFile في الصنف CSP).
// =====================================================================

#include <iostream>  // للطباعة على الشاشة
#include <fstream>   // لحفظ النتائج في ملف CSV
#include <string>    // لأسماء الأجهزة والخزائن
#include <ctime>     // لقياس زمن التنفيذ
using namespace std;

const int MAX_VMS = 10;          // أقصى عدد للأجهزة الافتراضية (المتغيرات)
const int MAX_RACKS = 5;         // أقصى عدد للخزائن (القيم)
const int MAX_CONSTRAINTS = 40;  // أقصى عدد للقيود
const int NONE = -1;             // تعني أن الجهاز لم يُعطَ خزانة بعد

// ---------------------------------------------------------------------
// الصنف 1: المجال (Domain)
// يحفظ الخزائن التي ما زال مسموحًا بها لجهاز واحد.
// ---------------------------------------------------------------------
class Domain {
private:
    bool allowed[MAX_RACKS];  // allowed[i] = true تعني أن الخزانة i مسموحة
    int size;                 // عدد الخزائن الكلي

public:
    Domain() {
        size = 0;
    }

    // في البداية تكون كل الخزائن مسموحة
    void reset(int rackCount) {
        size = rackCount;
        for (int i = 0; i < size; i++)
            allowed[i] = true;
    }

    bool has(int rack)    { return allowed[rack]; }
    void remove(int rack) { allowed[rack] = false; }

    // عدد الخزائن المسموحة المتبقية
    int count() {
        int total = 0;
        for (int i = 0; i < size; i++)
            if (allowed[i])
                total++;
        return total;
    }
};

// ---------------------------------------------------------------------
// الصنف 2: المتغير (Variable)
// يمثل جهازًا افتراضيًا واحدًا: اسمه، والخزانة المعطاة له، ومجاله.
// ---------------------------------------------------------------------
class Variable {
private:
    string name;
    int value;      // رقم الخزانة، أو NONE إذا لم يُعطَ قيمة بعد
    Domain domain;

public:
    Variable() {
        value = NONE;
    }

    void setName(string n)   { name = n; }
    string getName()         { return name; }
    int getValue()           { return value; }
    void setValue(int rack)  { value = rack; }
    Domain& getDomain()      { return domain; }
};

// ---------------------------------------------------------------------
// الصنف 3: القيد (Constraint) - صنف أب مجرد
// كل قيد يجيب عن سؤالين:
//   - هل يخص هذا الجهاز؟         involves
//   - هل هو متحقق الآن؟           isSatisfied
// قاعدة عامة: إذا كان أحد أجهزة القيد بلا قيمة، نعدّ القيد غير مخالَف.
// ---------------------------------------------------------------------
class Constraint {
public:
    virtual ~Constraint() {}
    virtual bool involves(int vm) = 0;
    virtual bool isSatisfied(Variable vms[]) = 0;
};

// القيد الأول (ثنائي) - عدم التقارب Anti-Affinity:
// الجهازان a و b لا يكونان في الخزانة نفسها.
class DifferentConstraint : public Constraint {
private:
    int a, b;

public:
    DifferentConstraint(int first, int second) {
        a = first;
        b = second;
    }

    bool involves(int vm) { return vm == a || vm == b; }

    bool isSatisfied(Variable vms[]) {
        if (vms[a].getValue() == NONE || vms[b].getValue() == NONE)
            return true;
        return vms[a].getValue() != vms[b].getValue();
    }
};

// القيد الثاني (ثنائي) - التحكم في السعة Capacity:
// الجهازان a و b لا يكونان معًا في الخزانة rack.
class NotBothConstraint : public Constraint {
private:
    int a, b, rack;

public:
    NotBothConstraint(int first, int second, int r) {
        a = first;
        b = second;
        rack = r;
    }

    bool involves(int vm) { return vm == a || vm == b; }

    bool isSatisfied(Variable vms[]) {
        if (vms[a].getValue() == NONE || vms[b].getValue() == NONE)
            return true;
        return !(vms[a].getValue() == rack && vms[b].getValue() == rack);
    }
};

// القيد الثالث (أحادي) - عزل الشبكة Network Isolation:
// الجهاز vm يوضع فقط في إحدى الخزائن المسموحة له.
class OnlyConstraint : public Constraint {
private:
    int vm;
    bool ok[MAX_RACKS];

public:
    // في البداية لا توجد خزانة مسموحة، ثم نضيفها واحدة واحدة بالدالة allow
    OnlyConstraint(int v) {
        vm = v;
        for (int i = 0; i < MAX_RACKS; i++)
            ok[i] = false;
    }

    void allow(int rack) { ok[rack] = true; }

    bool involves(int v) { return v == vm; }

    bool isSatisfied(Variable vms[]) {
        if (vms[vm].getValue() == NONE)
            return true;
        return ok[vms[vm].getValue()];
    }
};

// ---------------------------------------------------------------------
// الصنف 4: المسألة (CSP)
// تجمع المتغيرات X والمجالات D والقيود C في مكان واحد.
// ---------------------------------------------------------------------
class CSP {
private:
    string racks[MAX_RACKS];
    int rackCount;
    Variable vms[MAX_VMS];
    int vmCount;
    Constraint* constraints[MAX_CONSTRAINTS];
    int constraintCount;

public:
    CSP() {
        rackCount = 0;
        vmCount = 0;
        constraintCount = 0;
    }

    // نحذف القيود التي أنشأناها بـ new
    ~CSP() {
        for (int i = 0; i < constraintCount; i++)
            delete constraints[i];
    }

    void addRack(string name)  { racks[rackCount] = name; rackCount++; }
    void addVM(string name)    { vms[vmCount].setName(name); vmCount++; }
    void addConstraint(Constraint* c) { constraints[constraintCount] = c; constraintCount++; }

    // يبحث عن رقم الجهاز من اسمه
    int vm(string name) {
        for (int i = 0; i < vmCount; i++)
            if (vms[i].getName() == name)
                return i;
        return NONE;
    }

    // يبحث عن رقم الخزانة من اسمها
    int rack(string name) {
        for (int i = 0; i < rackCount; i++)
            if (racks[i] == name)
                return i;
        return NONE;
    }

    // يقرأ المسألة من ملف نصي، كل أمر في سطر:
    //   RACKS 3 RackA RackB RackC     (عدد الخزائن ثم أسماؤها)
    //   VMS 4 VM1 VM2 VM3 VM4         (عدد الأجهزة ثم أسماؤها)
    //   DIFFERENT VM1 VM2             (القيد الأول)
    //   NOT_BOTH VM3 VM4 RackC        (القيد الثاني)
    //   ONLY VM4 2 RackA RackB        (القيد الثالث: الجهاز، عدد الخزائن، أسماؤها)
    //   END                           (نهاية الملف)
    // والسطر الذي يبدأ بـ # تعليق يُتجاهل.
    // ترجع false إذا لم يُفتح الملف أو وُجد اسم غير معروف.
    bool loadFile(string fileName) {
        ifstream file(fileName);
        if (!file)
            return false;

        string word;
        while (file >> word) {
            if (word[0] == '#') {
                string rest;
                getline(file, rest);   // نتجاهل باقي سطر التعليق
            }
            else if (word == "END") {
                break;
            }
            else if (word == "RACKS") {
                int n;
                file >> n;
                for (int i = 0; i < n; i++) {
                    string name;
                    file >> name;
                    addRack(name);
                }
            }
            else if (word == "VMS") {
                int n;
                file >> n;
                for (int i = 0; i < n; i++) {
                    string name;
                    file >> name;
                    addVM(name);
                }
            }
            else if (word == "DIFFERENT") {
                string x, y;
                file >> x >> y;
                if (vm(x) == NONE || vm(y) == NONE)
                    return false;
                addConstraint(new DifferentConstraint(vm(x), vm(y)));
            }
            else if (word == "NOT_BOTH") {
                string x, y, r;
                file >> x >> y >> r;
                if (vm(x) == NONE || vm(y) == NONE || rack(r) == NONE)
                    return false;
                addConstraint(new NotBothConstraint(vm(x), vm(y), rack(r)));
            }
            else if (word == "ONLY") {
                string x;
                int n;
                file >> x >> n;
                if (vm(x) == NONE)
                    return false;
                OnlyConstraint* c = new OnlyConstraint(vm(x));
                addConstraint(c);   // نضيفه أولًا حتى يُحذف في المدمّر حتى لو حدث خطأ
                for (int i = 0; i < n; i++) {
                    string r;
                    file >> r;
                    if (rack(r) == NONE)
                        return false;
                    c->allow(rack(r));
                }
            }
            else {
                cout << "Unknown command: " << word << "\n";
                return false;
            }
        }
        return vmCount > 0 && rackCount > 0;
    }

    // يعيد المسألة إلى حالتها الأولى: لا قيم، وكل المجالات كاملة
    void reset() {
        for (int i = 0; i < vmCount; i++) {
            vms[i].setValue(NONE);
            vms[i].getDomain().reset(rackCount);
        }
    }

    // هل كل القيود التي تخص الجهاز vm متحققة؟
    bool isConsistent(int vm) {
        for (int i = 0; i < constraintCount; i++)
            if (constraints[i]->involves(vm) && !constraints[i]->isSatisfied(vms))
                return false;
        return true;
    }

    // الجاران: جهازان يربطهما قيد واحد على الأقل
    bool areNeighbors(int a, int b) {
        for (int i = 0; i < constraintCount; i++)
            if (constraints[i]->involves(a) && constraints[i]->involves(b))
                return true;
        return false;
    }

    int getVMCount()            { return vmCount; }
    int getRackCount()          { return rackCount; }
    string getRackName(int i)   { return racks[i]; }
    Variable& getVM(int i)      { return vms[i]; }
};

// ---------------------------------------------------------------------
// الصنف 5: النتائج (Results)
// الأرقام التي نحتاجها للمقارنة في التقرير.
// ---------------------------------------------------------------------
class Results {
public:
    bool found;              // هل وُجد حل؟
    int solution[MAX_VMS];   // الحل الذي وُجد
    int nodes;               // عدد العقد: مرات إعطاء جهاز قيمة لا تخالف أي قيد
    int backtracks;          // مرات نفاد القيم لجهاز والرجوع إلى الخلف

    Results() {
        found = false;
        nodes = 0;
        backtracks = 0;
        for (int i = 0; i < MAX_VMS; i++)
            solution[i] = NONE;
    }
};

// ---------------------------------------------------------------------
// الصنف 6: الحلّال (Solver) - صنف أب مجرد
// يحتوي على البحث التراجعي (Backtracking) مرة واحدة فقط.
// الأصناف الابنة تغيّر شيئين فقط:
//   - كيف نختار الجهاز التالي        chooseVM
//   - ماذا نفعل بعد إعطاء قيمة       afterAssign
// ---------------------------------------------------------------------
class Solver {
protected:
    CSP* problem;
    Results result;

    virtual int chooseVM() = 0;

    // الافتراضي: لا نفعل شيئًا بعد التعيين
    virtual bool afterAssign(int vm) {
        return true;
    }

    // الافتراضي: لا نحضّر شيئًا قبل البحث
    virtual bool prepare() {
        return true;
    }

    // البحث التراجعي (دالة عودية)
    // ترجع true إذا وجدنا حلًا
    bool backtrack() {
        int current = chooseVM();

        // كل الأجهزة أخذت قيمًا: وجدنا حلًا
        if (current == NONE) {
            result.found = true;
            for (int i = 0; i < problem->getVMCount(); i++)
                result.solution[i] = problem->getVM(i).getValue();
            return true;
        }

        for (int rack = 0; rack < problem->getRackCount(); rack++) {
            if (!problem->getVM(current).getDomain().has(rack))
                continue;

            // نجرب القيمة، فإن خالفت قيدًا نتركها
            problem->getVM(current).setValue(rack);
            if (!problem->isConsistent(current)) {
                problem->getVM(current).setValue(NONE);
                continue;
            }
            result.nodes++;

            // نحفظ نسخة من كل المجالات قبل أي حذف
            // حتى نعيدها كما كانت عند الرجوع إلى الخلف
            Domain saved[MAX_VMS];
            for (int i = 0; i < problem->getVMCount(); i++)
                saved[i] = problem->getVM(i).getDomain();

            if (afterAssign(current)) {
                if (backtrack())
                    return true;
            }

            // الرجوع إلى الخلف: نعيد المجالات ونمسح القيمة
            for (int i = 0; i < problem->getVMCount(); i++)
                problem->getVM(i).getDomain() = saved[i];
            problem->getVM(current).setValue(NONE);
        }

        // نفدت قيم هذا الجهاز
        result.backtracks++;
        return false;
    }

public:
    Solver(CSP* p) {
        problem = p;
    }

    virtual ~Solver() {}

    Results solve() {
        result = Results();
        problem->reset();
        if (prepare())
            backtrack();
        return result;
    }
};

// ---------------------------------------------------------------------
// الصنف 7: الحلّال العادي (NaiveSolver) - يرث من Solver
// يختار أول جهاز بلا قيمة حسب الترتيب، ولا يحذف أي قيم مسبقًا.
// ---------------------------------------------------------------------
class NaiveSolver : public Solver {
protected:
    int chooseVM() {
        for (int i = 0; i < problem->getVMCount(); i++)
            if (problem->getVM(i).getValue() == NONE)
                return i;
        return NONE;
    }

public:
    NaiveSolver(CSP* p) : Solver(p) {}
};

// ---------------------------------------------------------------------
// الصنف 8: الحلّال المحسَّن (SmartSolver) - يرث من Solver
// يستخدم MRV و Forward Checking معًا.
// ---------------------------------------------------------------------
class SmartSolver : public Solver {
private:
    // يحذف من مجال الجهاز vm كل قيمة تخالف قيدًا الآن
    // ويرجع false إذا أصبح المجال فارغًا
    bool removeBadValues(int vm) {
        for (int rack = 0; rack < problem->getRackCount(); rack++) {
            if (!problem->getVM(vm).getDomain().has(rack))
                continue;
            problem->getVM(vm).setValue(rack);           // تجربة مؤقتة
            bool ok = problem->isConsistent(vm);
            problem->getVM(vm).setValue(NONE);            // إلغاء التجربة
            if (!ok)
                problem->getVM(vm).getDomain().remove(rack);
        }
        return problem->getVM(vm).getDomain().count() > 0;
    }

protected:
    // MRV: نختار الجهاز الذي بقيت في مجاله أقل القيم
    // وعند التساوي نأخذ الأول في الترتيب
    int chooseVM() {
        int best = NONE;
        int smallest = MAX_RACKS + 1;
        for (int i = 0; i < problem->getVMCount(); i++) {
            if (problem->getVM(i).getValue() != NONE)
                continue;
            int left = problem->getVM(i).getDomain().count();
            if (left < smallest) {
                smallest = left;
                best = i;
            }
        }
        return best;
    }

    // Forward Checking: بعد إعطاء الجهاز vm قيمة
    // نحذف من جيرانه الذين بلا قيمة كل القيم التي لم تعد ممكنة
    bool afterAssign(int vm) {
        for (int other = 0; other < problem->getVMCount(); other++) {
            if (problem->getVM(other).getValue() != NONE)
                continue;
            if (!problem->areNeighbors(vm, other))
                continue;
            if (!removeBadValues(other))
                return false;   // مجال فارغ: طريق مسدود، نرجع مبكرًا
        }
        return true;
    }

    // قبل البحث نطبّق القيود الأحادية على المجالات
    // حتى يرى MRV العدد الحقيقي للقيم الممكنة من البداية
    bool prepare() {
        for (int i = 0; i < problem->getVMCount(); i++)
            if (!removeBadValues(i))
                return false;   // لا يوجد حل من البداية
        return true;
    }

public:
    SmartSolver(CSP* p) : Solver(p) {}
};

// =====================================================================
// الصنف 9: الطباعة (Printer)
// =====================================================================
class Printer {
private:
    // يطبع النص ثم يكمل بمسافات حتى يصل إلى العرض المطلوب
    void cell(string text, int width) {
        cout << text;
        for (int i = text.size(); i < width; i++)
            cout << ' ';
    }

public:
    void header() {
        cell("scenario", 24); cell("algorithm", 11); cell("found", 7);
        cell("nodes", 8); cell("backtracks", 12); cout << "time(sec)\n";
        cout << "-------------------------------------------------------------------------\n";
    }

    void row(string scenario, string algorithm, Results& r, double time) {
        cell(scenario, 24);
        cell(algorithm, 11);
        if (r.found)
            cell("yes", 7);
        else
            cell("no", 7);
        cell(to_string(r.nodes), 8);
        cell(to_string(r.backtracks), 12);
        cout << time << "\n";
    }

    void solution(CSP& p, Results& r) {
        if (!r.found) {
            cout << "  solution: none\n";
            return;
        }
        cout << "  solution: ";
        for (int i = 0; i < p.getVMCount(); i++)
            cout << p.getVM(i).getName() << "=" << p.getRackName(r.solution[i]) << "  ";
        cout << "\n";
    }
};

// ---------------------------------------------------------------------
// تشغيل الخوارزميتين على سيناريو واحد وحفظ النتائج
// ---------------------------------------------------------------------
void runScenario(CSP& p, string name, ofstream& file, Printer& printer) {
    string names[2] = {"NAIVE", "MRV_FC"};

    for (int k = 0; k < 2; k++) {
        Solver* s;
        if (k == 0)
            s = new NaiveSolver(&p);
        else
            s = new SmartSolver(&p);

        // البحث سريع جدًا، لذلك نكرره حتى يمر نصف ثانية
        // (أو 10000 مرة) ثم نقسم الزمن على عدد المرات
        Results r;
        int runs = 0;
        clock_t start = clock();
        do {
            r = s->solve();
            runs++;
        } while (runs < 10000 && clock() - start < CLOCKS_PER_SEC / 2);
        double seconds = double(clock() - start) / CLOCKS_PER_SEC / runs;

        printer.row(name, names[k], r, seconds);
        printer.solution(p, r);
        file << name << "," << names[k] << "," << r.found << ","
             << r.nodes << "," << r.backtracks << "," << seconds << "\n";
        delete s;
    }
}

// يأخذ اسم الملف بدون المجلد، مثل: inputs/S1_base.txt -> S1_base.txt
string shortName(string path) {
    int start = 0;
    for (int i = 0; i < (int)path.size(); i++)
        if (path[i] == '/' || path[i] == '\\')
            start = i + 1;
    return path.substr(start);
}

// طريقة التشغيل: نمرر ملفًا نصيًا واحدًا أو أكثر
//   server_csp inputs/S1_base.txt
//   server_csp inputs/S1_base.txt inputs/S2_no_isolation.txt ...
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: server_csp input_file [more input files ...]\n";
        return 1;
    }

    ofstream file("results.csv");
    if (!file) {
        cout << "Error: cannot create results.csv\n";
        return 1;
    }
    file << "scenario,algorithm,found(1=yes),nodes,backtracks,time_sec\n";
    Printer printer;
    printer.header();

    // نحل كل ملف على حدة
    for (int i = 1; i < argc; i++) {
        CSP p;
        if (!p.loadFile(argv[i])) {
            cout << "Error: cannot read " << argv[i] << "\n";
            continue;
        }
        runScenario(p, shortName(argv[i]), file, printer);
    }

    cout << "\nResults saved in results.csv\n";
    return 0;
}

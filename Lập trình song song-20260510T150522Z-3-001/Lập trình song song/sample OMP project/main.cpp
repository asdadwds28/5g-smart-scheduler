#include"mylib.h"
#include<omp.h>
#include<chrono>
int main()
{
    Test t;
    t.id=100;
    t.name="Pham Van A";
    t.sayHello();
    auto start = chrono::steady_clock::now();
    bool showed=false;
    #pragma omp parallel for
    for(int j=0;j<400000;j++)
        for(int i=0;i<100000;i++)
        {
            float a=100/20.25*30+(100*2.5);
            if(!showed && omp_get_thread_num()==0)
                {
                    cout << "num threads: " << omp_get_num_threads() << "\n";
                    showed=true;
                }
        }
    
    auto end = chrono::steady_clock::now();
    cout << "Elapsed time in microseconds: "
		 << chrono::duration_cast<chrono::microseconds>(end - start).count()
		 << " µs" << endl;
    return (0);
}
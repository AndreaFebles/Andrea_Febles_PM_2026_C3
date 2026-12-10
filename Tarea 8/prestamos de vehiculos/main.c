#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100
#define ARCH "creditos.json"

typedef struct Pago {
    int mes;           /* 0 = abono extraordinario */
    int pagado;        /* 1 = pagado, 0 = pendiente */
    float monto;
    struct Pago *sig;
} Pago;

typedef struct Credito {
    int id;
    char nombre[MAX];
    char marca[MAX];
    char modelo[MAX];
    int anio;
    float monto;       /* monto total del credito */
    float cuota;       /* cuota mensual */
    float saldo;       /* saldo restante */
    int meses;         /* plazo total */
    Pago *pagos;       /* lista de pagos mensuales */
    struct Credito *sig;
} Credito;

static Credito *lista = NULL;
static int ultId = 0;

/* ---------- prototipos (evitan errores de declaracion implicita) ---------- */
static void limpiar(void);
static void leer(char *s, int n);
static void agregar(void);
static Credito* buscar(int id);
static void borrar(int id);
static void pagar(void);
static void reporte(void);
static void guardar(void);
static int  leerEnteroJson(char *json, const char *key);
static float leerFloatJson(char *json, const char *key);
static void leerStrJson(char *json, const char *key, char *out, int n);
static void cargar(void);

/* ---------- util ---------- */
static void limpiar(void){ int c; while((c=getchar())!='\n' && c!=EOF); }

static void leer(char *s,int n){
    if(fgets(s,n,stdin)){
        size_t l=strlen(s);
        if(l>0 && s[l-1]=='\n') s[l-1]=0;
    } else s[0]=0;
}

/* ---------- alta ---------- */
static void agregar(void){
    Credito *c = (Credito*)malloc(sizeof(Credito));
    if(!c){ printf("Sin memoria.\n"); return; }
    ultId++;
    c->id = ultId;
    printf("Nombre cliente: "); leer(c->nombre,MAX);
    printf("Marca vehiculo: "); leer(c->marca,MAX);
    printf("Modelo: "); leer(c->modelo,MAX);
    printf("Anio: "); scanf("%d",&c->anio); limpiar();
    printf("Monto credito: "); scanf("%f",&c->monto); limpiar();
    printf("Tasa anual (%%): "); float tasa; scanf("%f",&tasa); limpiar();
    printf("Plazo (meses): "); scanf("%d",&c->meses); limpiar();

    c->cuota = c->monto / c->meses;
    c->saldo = c->monto;
    c->pagos = NULL;
    for(int m=1; m<=c->meses; m++){
        Pago *p = (Pago*)malloc(sizeof(Pago));
        p->mes = m; p->pagado = 0; p->monto = c->cuota; p->sig = c->pagos; c->pagos = p;
    }
    c->sig = lista; lista = c;
    printf("Credito ID %d creado. Cuota: %.2f\n", c->id, c->cuota);
}

/* ---------- buscar ---------- */
static Credito* buscar(int id){
    Credito *c = lista;
    while(c){ if(c->id==id) return c; c=c->sig; }
    return NULL;
}

/* ---------- borrar ---------- */
static void borrar(int id){
    Credito *c = lista, *ant = NULL;
    while(c){
        if(c->id==id){
            Pago *p = c->pagos;
            while(p){ Pago *s = p->sig; free(p); p = s; }
            if(ant) ant->sig = c->sig; else lista = c->sig;
            free(c);
            printf("Borrado ID %d.\n", id);
            return;
        }
        ant = c; c = c->sig;
    }
    printf("No existe ID %d.\n", id);
}

/* ---------- pagar mes / abono ---------- */
static void pagar(void){
    int id; printf("ID credito: "); scanf("%d",&id); limpiar();
    Credito *c = buscar(id);
    if(!c){ printf("No existe.\n"); return; }
    printf("1. Pago mensual  2. Abono al capital\nOpcion: ");
    int op; scanf("%d",&op); limpiar();
    if(op==1){
        int m; printf("Mes (1-%d): ", c->meses); scanf("%d",&m); limpiar();
        Pago *p = c->pagos;
        while(p && p->mes!=m) p=p->sig;
        if(!p){ printf("Mes invalido.\n"); return; }
        if(p->pagado){ printf("Ya pagado.\n"); return; }
        printf("Monto a pagar (cuota %.2f): ", c->cuota); float x; scanf("%f",&x); limpiar();
        p->pagado = 1; p->monto = x;
        c->saldo -= x; if(c->saldo<0) c->saldo = 0;
        printf("Pagado. Saldo: %.2f\n", c->saldo);
    } else {
        printf("Monto abono: "); float x; scanf("%f",&x); limpiar();
        Pago *p = (Pago*)malloc(sizeof(Pago));
        p->mes = 0; p->pagado = 1; p->monto = x; p->sig = c->pagos; c->pagos = p;
        c->saldo -= x; if(c->saldo<0) c->saldo = 0;
        printf("Abono aplicado. Saldo: %.2f\n", c->saldo);
    }
}

/* ---------- reporte ---------- */
static void reporte(void){
    int id; printf("ID credito: "); scanf("%d",&id); limpiar();
    Credito *c = buscar(id);
    if(!c){ printf("No existe.\n"); return; }
    printf("\n=== REPORTE ID %d ===\n", c->id);
    printf("Cliente: %s | %s %s %d\n", c->nombre, c->marca, c->modelo, c->anio);
    printf("Monto: %.2f | Cuota: %.2f | Plazo: %d | Saldo: %.2f\n\n",
           c->monto, c->cuota, c->meses, c->saldo);
    printf("%-6s %-10s %-10s\n","Mes","Monto","Estado");
    printf("-----------------------------\n");

    /* ordenar pagos por mes con arreglo temporal */
    int n=0; Pago *p=c->pagos;
    while(p){ n++; p=p->sig; }
    Pago **a = (Pago**)malloc(n*sizeof(Pago*));
    p=c->pagos; int i=0;
    while(p){ a[i++]=p; p=p->sig; }
    for(int x=0;x<n-1;x++)
        for(int y=0;y<n-x-1;y++)
            if(a[y]->mes>a[y+1]->mes){ Pago *t=a[y]; a[y]=a[y+1]; a[y+1]=t; }

    for(i=0;i<n;i++){
        p=a[i];
        printf("%-6d %-10.2f %-10s\n",
               p->mes==0?-1:p->mes, p->monto, p->pagado?"PAGADO":"PENDIENTE");
    }
    free(a);
    printf("-----------------------------\n");
    printf("SALDO PENDIENTE: %.2f\n", c->saldo);
}

/* ---------- JSON ---------- */
static void guardar(void){
    FILE *f = fopen(ARCH,"w");
    if(!f){ perror("Error guardar"); return; }
    fprintf(f,"{\"id_ultimo\":%d,\"creditos\":[", ultId);
    Credito *c=lista; int prim=1;
    while(c){
        if(!prim) fprintf(f,","); prim=0;
        fprintf(f,"{\"id\":%d,\"nombre\":\"%s\",\"marca\":\"%s\",\"modelo\":\"%s\",\"anio\":%d,\"monto\":%.2f,\"cuota\":%.2f,\"saldo\":%.2f,\"meses\":%d,\"pagos\":[",
            c->id,c->nombre,c->marca,c->modelo,c->anio,c->monto,c->cuota,c->saldo,c->meses);
        Pago *p=c->pagos; int pp=1;
        while(p){
            if(!pp) fprintf(f,","); pp=0;
            fprintf(f,"{\"mes\":%d,\"pagado\":%d,\"monto\":%.2f}",p->mes,p->pagado?1:0,p->monto);
            p=p->sig;
        }
        fprintf(f,"]}");
        c=c->sig;
    }
    fprintf(f,"]}");
    fclose(f);
    printf("Guardado en %s\n", ARCH);
}

static int leerEnteroJson(char *json, const char *key){
    char k[60]; sprintf(k,"\"%s\":",key);
    char *p=strstr(json,k);
    if(!p) return 0;
    p+=strlen(k);
    int v; sscanf(p,"%d",&v); return v;
}

static float leerFloatJson(char *json, const char *key){
    char k[60]; sprintf(k,"\"%s\":",key);
    char *p=strstr(json,k);
    if(!p) return 0;
    p+=strlen(k);
    float v; sscanf(p,"%f",&v); return v;
}

static void leerStrJson(char *json, const char *key, char *out,int n){
    char k[80]; sprintf(k,"\"%s\":\"",key);
    char *p=strstr(json,k);
    if(!p){ out[0]=0; return; }
    p+=strlen(k); int i=0;
    while(*p && *p!='"' && i<n-1) out[i++]=*p++;
    out[i]=0;
}

static void cargar(void){
    FILE *f=fopen(ARCH,"r");
    if(!f){ printf("No hay archivo %s.\n",ARCH); return; }
    fseek(f,0,SEEK_END); long t=ftell(f); fseek(f,0,SEEK_SET);
    char *j=(char*)malloc(t+1); fread(j,1,t,f); j[t]=0; fclose(f);
    ultId = leerEnteroJson(j,"id_ultimo");

    char *p=j;
    while((p=strstr(p,"{\"id\":"))){
        Credito *c=(Credito*)malloc(sizeof(Credito));
        c->id=leerEnteroJson(p,"id");
        leerStrJson(p,"nombre",c->nombre,MAX);
        leerStrJson(p,"marca",c->marca,MAX);
        leerStrJson(p,"modelo",c->modelo,MAX);
        c->anio=leerEnteroJson(p,"anio");
        c->monto=leerFloatJson(p,"monto");
        c->cuota=leerFloatJson(p,"cuota");
        c->saldo=leerFloatJson(p,"saldo");
        c->meses=leerEnteroJson(p,"meses");
        c->pagos=NULL;
        c->sig=lista; lista=c;

        char *pa=strstr(p,"\"pagos\":[");
        if(pa){
            pa+=strlen("\"pagos\":[");
            while((pa=strstr(pa,"{\"mes\":"))){
                Pago *pg=(Pago*)malloc(sizeof(Pago));
                pg->mes=leerEnteroJson(pa,"mes");
                pg->pagado=leerEnteroJson(pa,"pagado");
                pg->monto=leerFloatJson(pa,"monto");
                pg->sig=c->pagos; c->pagos=pg;
                char *fin=strstr(pa,"}");
                if(!fin) break;
                pa=fin+1;
            }
        }
        char *fin=strstr(p,"}");
        if(!fin) break;
        p=fin+1;
    }
    free(j);
    printf("Cargado desde %s\n", ARCH);
}

/* ---------- menu ---------- */
int main(void){
    int op;
    do{
        printf("\n=== PRESTAMOS VEHICULOS ===\n");
        printf("1. Agregar credito\n");
        printf("2. Buscar credito\n");
        printf("3. Borrar credito\n");
        printf("4. Pagar mensualidad / abono\n");
        printf("5. Reporte de pago\n");
        printf("6. Guardar JSON\n");
        printf("7. Cargar JSON\n");
        printf("0. Salir\n");
        printf("Opcion: ");
        if(scanf("%d",&op)!=1){ limpiar(); op=-1; } else limpiar();
        switch(op){
            case 1: agregar(); break;
            case 2: { int id; printf("ID: "); scanf("%d",&id); limpiar();
                      Credito *c=buscar(id);
                      if(c) printf("%s | %s %s %d | Saldo %.2f\n",c->nombre,c->marca,c->modelo,c->anio,c->saldo);
                      else printf("No existe.\n"); break; }
            case 3: { int id; printf("ID a borrar: "); scanf("%d",&id); limpiar(); borrar(id); break; }
            case 4: pagar(); break;
            case 5: reporte(); break;
            case 6: guardar(); break;
            case 7: cargar(); break;
        }
    }while(op!=0);
    return 0;
}

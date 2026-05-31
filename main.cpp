#ifndef _HAS_STD_BYTE
#define _HAS_STD_BYTE 0
#endif

#include <mysql.h>
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <iomanip>
#include <cctype>

// Inclusión de las clases del proyecto
#include "Cliente.h"
#include "Empleado.h"
#include "Producto.h"
#include "Venta.h"

using namespace std;

// Prototipos de funciones para mantener el orden del archivo
void dibujarInterfazFactura(char serie, int no_fact, const string& nit, const Cliente& c, const Empleado& emp, const vector<Carrito>& carrito);
void menu_ventas();
void menu_clientes();
void sub_menu_empleados();
void sub_menu_clientes();

// =========================================================================
// FUNCIÓN AUXILIAR: DIBUJA EL FORMATO LIMPIO DE LA FACTURA EN CASCADA
// =========================================================================
void dibujarInterfazFactura(char serie, int no_fact, const string& nit, const Cliente& c, const Empleado& emp, const vector<Carrito>& carrito) {
    system("cls");
    cout << "==========================================================" << endl;
    cout << "                   S U P E R M E R C A D O                 " << endl;
    cout << "==========================================================" << endl;
    cout << "Factura Serie: " << serie << "   No. Factura: " << no_fact << endl;
    cout << "Cliente:       " << c.getNombres() << " " << c.getApellidos() << " | NIT: " << nit << endl;
    cout << "Cajero:        " << emp.getNombres() << " " << emp.getApellidos() << endl;
    cout << "----------------------------------------------------------" << endl;
    cout << left << setw(6) << "Cant." << setw(25) << "| Descripcion" << setw(12) << "| P. Unit" << "| Subtotal" << endl;
    cout << "----------------------------------------------------------" << endl;

    double total_acumulado = 0.0;
    for (auto const& item : carrito) {
        double sub = item.cantidad * item.precio_unitario;
        total_acumulado += sub;

        string desc_corta = item.nombre_producto;
        if (desc_corta.length() > 22) desc_corta = desc_corta.substr(0, 19) + "...";

        cout << left << setw(6) << item.cantidad
            << "| " << setw(23) << desc_corta
            << "| Q" << setw(9) << fixed << setprecision(2) << item.precio_unitario
            << "| Q" << sub << endl;
    }
    cout << "----------------------------------------------------------" << endl;
    cout << right << setw(48) << "TOTAL ACUMULADO: Q" << total_acumulado << endl;
    cout << "==========================================================" << endl;
}
// =========================================================================
// 1. CONTROLADOR DE FLUJO DE FACTURACIÓN (PUNTO DE VENTA)
// =========================================================================
void menu_ventas() {
    Venta v; Cliente c; Producto p; Empleado emp; vector<Carrito> mi_carrito;
    string nit_buscado; int id_emp, id_prod, cant, no_fact; char serie, agregar_mas;

    system("cls");
    cout << "===== INICIALIZANDO SESION DE FACTURACION =====" << endl;

    cout << "Ingrese NIT del Cliente: "; cin >> nit_buscado;
    cin.ignore(10000, '\n');

    // Si el cliente no existe, se abre el subproceso para registrarlo en caliente
    if (!c.buscarNit(nit_buscado)) {
        cout << "\n[?] El cliente no esta registrado. ¿Desea registrarlo ahora? (s/n): ";
        char resp; cin >> resp;
        cin.ignore(10000, '\n');

        if (resp == 's' || resp == 'S') {
            string nom, ape, dir, tel, mail; int gen;
            cout << "\n--- REGISTRO DE NUEVO CLIENTE ---" << endl;
            cout << "Nombres: "; getline(cin, nom);
            cout << "Apellidos: "; getline(cin, ape);
            cout << "Direccion: "; getline(cin, dir);
            cout << "Telefono (8 digitos): "; getline(cin, tel);
            cout << "Genero (0:F, 1:M): "; cin >> gen; cin.ignore(10000, '\n');
            cout << "Correo: "; getline(cin, mail);

            try {
                c = Cliente(nom, ape, dir, tel, gen, nit_buscado, mail);
                if (c.crear()) {
                    cout << ">> [OK] Cliente guardado y seleccionado para la venta." << endl;
                    c.buscarNit(nit_buscado); // Recarga para amarrar el ID autogenerado
                    system("pause");
                }
                else {
                    cout << "xx Error: No se pudo guardar el cliente. Venta abortada. xx" << endl;
                    system("pause"); return;
                }
            }
            catch (const std::invalid_argument& e) {
                cout << "\nxx Registro cancelado: " << e.what() << " xx" << endl;
                system("pause"); return;
            }
        }
        else {
            cout << "\n[Aviso] No se puede facturar a un cliente no registrado." << endl;
            system("pause"); return;
        }
    }

    // Validación del Cajero
    cout << "ID del Empleado (Cajero): "; cin >> id_emp;
    cin.ignore(10000, '\n');
    if (!emp.buscarPorId(id_emp)) {
        cout << "\nxx Error: El ID de empleado no existe. xx" << endl;
        system("pause"); return;
    }

    // =========================================================================
    // CAMBIO APLICADO: SERIE AUTOMÁTICA Y FIJA 'A'
    // =========================================================================
    serie = 'A'; // Se asigna automáticamente la Serie A
    no_fact = v.obtenerSiguienteNumeroFactura(serie); // El sistema busca el correlativo para la Serie A

    // BUCLE DE CARGA DE PRODUCTOS EN CASCADA
    do {
        // Redibujamos la factura limpia arriba
        dibujarInterfazFactura(serie, no_fact, nit_buscado, c, emp, mi_carrito);

        cout << "\n[Area de Entrada] -> Ingrese ID del Producto: ";
        if (!(cin >> id_prod)) { cin.clear(); cin.ignore(10000, '\n'); continue; }

        if (p.buscarPorId(id_prod)) {
            // Muestra de control temporal de stock (Desaparecerá al limpiar la pantalla)
            cout << "   -> [STOCK] " << p.getProducto() << " | Precio: Q" << p.getPrecioVenta() << " | Disponible: " << p.getExistencia() << " u." << endl;
            cout << "   -> Ingrese Cantidad: "; cin >> cant;

            if (cant > 0 && cant <= p.getExistencia()) {
                mi_carrito.push_back({ id_prod, p.getProducto(), cant, p.getPrecioVenta() });

                // Redibujamos inmediatamente para mostrar la nueva línea en formato factura limpio
                dibujarInterfazFactura(serie, no_fact, nit_buscado, c, emp, mi_carrito);
            }
            else {
                cout << "\nxx Error: Cantidad no valida o superior al stock. xx" << endl;
                system("pause");
            }
        }
        else {
            cout << "\nxx Error: El ID de producto no existe. xx" << endl;
            system("pause");
        }

        cout << "\n¿Desea escanear otro producto? (s/n): "; cin >> agregar_mas;
        cin.ignore(10000, '\n');

    } while ((agregar_mas == 's' || agregar_mas == 'S') || mi_carrito.empty());

    // IMPRESIÓN FINAL DEFINITIVA Y EXCLUSIVA DE LA FACTURA
    dibujarInterfazFactura(serie, no_fact, nit_buscado, c, emp, mi_carrito);
    cout << "                 [CIERRE COMPLETO DE FACTURA]              " << endl;
    cout << "==========================================================" << endl;
    cout << "\nGuardando transaccion en el servidor MySQL..." << endl;

    v.ejecutarVenta(c.getId(), id_emp, serie, no_fact, mi_carrito);
    system("pause");
}

// =========================================================================
// 2. GESTIÓN INDEPENDIENTE DE CLIENTES
// =========================================================================
void menu_clientes() {
    Cliente c; int op; string n, a, ni, dir, tel, mail; int gen;
    system("cls");
    cout << "--- GESTION DE CLIENTES ---\n1. Ver Listado\n2. Nuevo Cliente\n3. Regresar\nOpcion: ";
    cin >> op; cin.ignore(10000, '\n');

    if (op == 1) { c.leer(); system("pause"); }
    if (op == 2) {
        cout << "NIT: "; getline(cin, ni);
        if (c.buscarNit(ni)) {
            cout << "El NIT ya se encuentra registrado en el sistema." << endl;
        }
        else {
            cout << "Nombres: "; getline(cin, n);
            cout << "Apellidos: "; getline(cin, a);
            cout << "Direccion: "; getline(cin, dir);
            cout << "Telefono: "; getline(cin, tel);
            cout << "Genero (1=M, 0=F): "; cin >> gen; cin.ignore(10000, '\n');
            cout << "Correo Electronico: "; getline(cin, mail);

            try {
                c = Cliente(n, a, dir, tel, gen, ni, mail);
                if (c.crear()) cout << ">> Cliente guardado exitosamente." << endl;
            }
            catch (const std::invalid_argument& e) {
                cout << "\nxx Registro cancelado: " << e.what() << " xx" << endl;
            }
        }
        system("pause");
    }
}

// =========================================================================
// 3. SUB-MENÚ EXCLUSIVO PARA EMPLEADOS (ROL ADMINISTRATIVO)
// =========================================================================
void sub_menu_empleados() {
    Empleado emp; int id_emp; string pass_cui;
    system("cls");
    cout << "========================================" << endl;
    cout << "     LOGIN CONTROL ADMINISTRATIVO" << endl;
    cout << "========================================" << endl;
    cout << "ID de Empleado: "; cin >> id_emp;
    cin.ignore(10000, '\n');
    cout << "Contraseña (CUI): "; getline(cin, pass_cui);

    if (!emp.autenticar(id_emp, pass_cui)) {
        cout << "\n[RECHAZADO] Credenciales incorrectas o sin permisos.\n" << endl;
        system("pause"); return;
    }

    int op;
    do {
        system("cls");
        cout << "==== PANEL DE CONTROL DE INVENTARIOS ====" << endl;
        cout << "1. Ver Stock en Bodegas" << endl;
        cout << "2. Modificar/Ingresar Producto Nuevo" << endl;
        cout << "3. Administrar Clientes" << endl;
        cout << "4. Cerrar Sesion Administrativa" << endl;
        cout << "----------------------------------------" << endl;
        cout << "Seleccione: "; cin >> op; cin.ignore(10000, '\n');

        if (op == 2) {
            string pr, ds, img; int mr, st; double cst, vnt;
            cout << "Producto: "; getline(cin, pr);
            cout << "ID Marca: "; cin >> mr; cin.ignore(10000, '\n');
            cout << "Descripcion: "; getline(cin, ds);
            cout << "Imagen (nombre archivo): "; getline(cin, img);
            cout << "Precio Costo: "; cin >> cst;
            cout << "Precio Venta: "; cin >> vnt;
            cout << "Existencia Inicial: "; cin >> st;
            cin.ignore(10000, '\n');

            try {
                Producto nuevoP(pr, mr, ds, img, cst, vnt, st);
                if (nuevoP.crear()) cout << ">> Producto agregado al inventario con exito." << endl;
            }
            catch (const std::invalid_argument& e) {
                cout << "Error de ingreso: " << e.what() << endl;
            }
            system("pause");
        }
        else if (op == 1) { Producto p; p.leer(); system("pause"); }
        else if (op == 3) { menu_clientes(); }
    } while (op != 4);
}

// =========================================================================
// 4. SUB-MENÚ EXCLUSIVO PARA PERFIL CLIENTE / ATENCIÓN
// =========================================================================
void sub_menu_clientes() {
    int op;
    do {
        system("cls");
        cout << "========================================" << endl;
        cout << "          PORTAL DE ATENCION" << endl;
        cout << "========================================" << endl;
        cout << "1. Catalogo de Precios" << endl;
        cout << "2. Proceder al Cobro/Facturacion" << endl;
        cout << "3. Regresar" << endl;
        cout << "----------------------------------------" << endl;
        cout << "Seleccione una opcion: "; cin >> op;
        cin.ignore(10000, '\n');

        switch (op) {
        case 1: { Producto p; p.leer(); system("pause"); break; }
        case 2: menu_ventas(); break;
        }
    } while (op != 3);
}

// =========================================================================
// 5. ENTRADA PRINCIPAL DEL SISTEMA
// =========================================================================
int main() {
    int m_op;
    do {
        system("cls");
        cout << "========================================" << endl;
        cout << "       SUPERMERCADO - TERMINAL" << endl;
        cout << "========================================" << endl;
        cout << "1. Entrar como EMPLEADO" << endl;
        cout << "2. Entrar como CLIENTE" << endl;
        cout << "3. Apagar terminal" << endl;
        cout << "----------------------------------------" << endl;
        cout << "Seleccione un perfil: ";

        if (!(cin >> m_op)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        cin.ignore(10000, '\n');

        switch (m_op) {
        case 1: sub_menu_empleados(); break;
        case 2: sub_menu_clientes(); break;
        }
    } while (m_op != 3);

    return 0;
}
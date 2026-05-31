#pragma once
#include <mysql.h>
#include <vector>
#include <string>
#include <iostream>
#include <cstring>
#include <iomanip> // Para dar formato estético a los números decimales
#include "ConexionBD.h"

// Struct actualizado con soporte para nombres y consistencia en Double
struct Carrito {
    int id_producto;
    std::string nombre_producto;
    int cantidad;
    double precio_unitario;
};

class Venta {
private:
    // Método privado para validar existencias en el servidor antes de la transacción
    int obtenerExistencia(MYSQL* conector, int id_prod) {
        std::string query = "SELECT existencia FROM productos WHERE id_producto = " + std::to_string(id_prod);
        if (mysql_query(conector, query.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conector);
            if (res) {
                MYSQL_ROW fila = mysql_fetch_row(res);
                int stock = (fila && fila[0] != NULL) ? std::stoi(fila[0]) : 0;
                mysql_free_result(res);
                return stock;
            }
        }
        return 0;
    }

public:
    // ==== REQUERIMIENTO 3: AUTOMATIZACIÓN DE CORRELATIVOS ====
    int obtenerSiguienteNumeroFactura(char serie) {
        ConexionBD cn;
        cn.abrir_conexion();
        MYSQL* conn = cn.getConector();
        int siguiente_no = 1; // Si la tabla está vacía, empieza en 1

        if (conn) {
            // Buscamos el número más alto registrado en esa serie específica
            std::string query = "SELECT MAX(no_factura) FROM ventas WHERE serie = '" + std::string(1, serie) + "'";
            if (mysql_query(conn, query.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res) {
                    MYSQL_ROW fila = mysql_fetch_row(res);
                    if (fila && fila[0] != NULL) {
                        siguiente_no = std::stoi(fila[0]) + 1; // Sumamos 1 al correlativo anterior
                    }
                    mysql_free_result(res);
                }
            }
        }
        cn.cerrar_conexion();
        return siguiente_no;
    }

    // ==== INTERFAZ DE USUARIO Y VALIDACIONES ====
    void iniciarProcesoVenta() {
        ConexionBD cn;
        cn.abrir_conexion();
        MYSQL* conn = cn.getConector();

        if (!conn) {
            std::cerr << "Error: No se pudo conectar a la base de datos." << std::endl;
            return;
        }

        int id_empleado = 0, id_cliente = 0;
        std::string nit_cliente, nombre_cliente;
        char serie = 'A'; // Puedes pedirla por consola si manejan varias series

        std::cout << "\n=============================================" << std::endl;
        std::cout << "          INICIO DE NUEVA FACTURACION        " << std::endl;
        std::cout << "=============================================" << std::endl;

        // 1. Mostrar empleado automáticamente
        std::cout << "Ingrese el ID del empleado en turno: ";
        std::cin >> id_empleado;
        std::string query_emp = "SELECT nombres, apellidos FROM empleados WHERE id_empleado = " + std::to_string(id_empleado);
        if (mysql_query(conn, query_emp.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                std::cout << "-> Atendido por: " << row[0] << " " << row[1] << "\n" << std::endl;
            }
            else {
                std::cout << "xx Error: Empleado no encontrado. Abortando venta. xx" << std::endl;
                mysql_free_result(res);
                cn.cerrar_conexion();
                return;
            }
            mysql_free_result(res);
        }

        // 2. Solicitar datos al cliente / Autocompletar
        std::cout << "Ingrese el NIT del cliente (o 'CF' si no tiene): ";
        std::cin >> nit_cliente;
        std::string query_cli = "SELECT id_cliente, nombres, apellidos FROM clientes WHERE nit = '" + nit_cliente + "'";
        if (mysql_query(conn, query_cli.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                id_cliente = std::stoi(row[0]);
                nombre_cliente = std::string(row[1]) + " " + std::string(row[2]);
                std::cout << "-> Cliente encontrado: " << nombre_cliente << "\n" << std::endl;
            }
            else {
                std::cout << "-> Cliente nuevo. Procediendo a registrar..." << std::endl;
                std::string nombres, apellidos;
                std::cin.ignore(); // Limpiar el buffer
                std::cout << "Nombres: "; std::getline(std::cin, nombres);
                std::cout << "Apellidos: "; std::getline(std::cin, apellidos);

                std::string insert_cli = "INSERT INTO clientes(nombres, apellidos, nit) VALUES ('" + nombres + "', '" + apellidos + "', '" + nit_cliente + "')";
                mysql_query(conn, insert_cli.c_str());
                id_cliente = (int)mysql_insert_id(conn);
                nombre_cliente = nombres + " " + apellidos;
                std::cout << "-> Cliente registrado exitosamente.\n" << std::endl;
            }
            mysql_free_result(res);
        }

        // 3. Generar número de factura y preparar el ciclo de ventas en tiempo real
        int no_factura = obtenerSiguienteNumeroFactura(serie);
        std::vector<Carrito> detalles;
        double total_venta = 0.0;
        int id_prod = -1;

        // 4. Ciclo de escaneo e impresión de factura en tiempo real
        do {
            system("cls"); // Limpia la pantalla en cada vuelta

            // --- DIBUJAR LA FACTURA EN TIEMPO REAL ---
            std::cout << "==========================================================" << std::endl;
            std::cout << "                   S U P E R M E R C A D O                " << std::endl;
            std::cout << "==========================================================" << std::endl;
            std::cout << "Factura Serie: " << serie << "   No. Factura: " << no_factura << std::endl;
            std::cout << "NIT: " << nit_cliente << "         Cliente: " << nombre_cliente << std::endl;
            std::cout << "Cajero ID:     " << id_empleado << std::endl;
            std::cout << "----------------------------------------------------------" << std::endl;
            std::cout << std::left << std::setw(6) << "CANT" << std::setw(25) << "DESCRIPCION" << std::setw(12) << "P. UNIT" << "SUBTOTAL" << std::endl;
            std::cout << "----------------------------------------------------------" << std::endl;

            total_venta = 0.0;

            if (detalles.empty()) {
                std::cout << "              (El carrito de compras esta vacio)          " << std::endl;
            }
            else {
                for (auto const& item : detalles) {
                    double sub = item.cantidad * item.precio_unitario;
                    total_venta += sub;

                    std::string desc = item.nombre_producto;
                    if (desc.length() > 23) desc = desc.substr(0, 20) + "...";
                    else desc.append(23 - desc.length(), ' ');

                    std::cout << std::left << std::setw(6) << item.cantidad
                        << desc << "  Q" << std::setw(9) << item.precio_unitario
                        << " Q" << sub << std::endl;
                }
            }

            std::cout << "----------------------------------------------------------" << std::endl;
            std::cout << std::right << std::setw(44) << "TOTAL ACUMULADO: Q" << total_venta << std::endl;
            std::cout << "==========================================================\n" << std::endl;

            // --- PEDIR NUEVO PRODUCTO ---
            std::cout << ">> Ingrese ID del Producto (o presione '0' para COBRAR): ";
            if (!(std::cin >> id_prod)) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                id_prod = -1;
                continue;
            }

            if (id_prod != 0) {
                int cant;
                std::string query_prod = "SELECT producto, precio_venta, existencia FROM productos WHERE id_producto = " + std::to_string(id_prod);

                if (mysql_query(conn, query_prod.c_str()) == 0) {
                    MYSQL_RES* res = mysql_store_result(conn);
                    if (res) {
                        MYSQL_ROW row = mysql_fetch_row(res);
                        if (row) {
                            std::string nombre_prod = row[0];
                            double precio = std::stod(row[1]);
                            int existencia = std::stoi(row[2]);

                            std::cout << "-> " << nombre_prod << " (Precio: Q" << precio << ") | Stock disponible: " << existencia << std::endl;
                            std::cout << "Cantidad a llevar: ";
                            std::cin >> cant;

                            if (cant > existencia) {
                                std::cout << "\nxx Error: Stock insuficiente. Solo quedan " << existencia << " unidades. xx" << std::endl;
                            }
                            else if (cant > 0) {
                                Carrito item = { id_prod, nombre_prod, cant, precio };
                                detalles.push_back(item);
                                std::cout << "\n[OK] Producto agregado exitosamente." << std::endl;
                            }
                        }
                        else {
                            std::cout << "\nxx Error: El ID de producto ingresado no existe. xx" << std::endl;
                        }
                        mysql_free_result(res);
                    }
                }
                else {
                    std::cout << "\nxx Error al consultar la base de datos. xx" << std::endl;
                }
                system("pause"); // Pequeña pausa para leer alertas antes de que se limpie la pantalla
            }

        } while (id_prod != 0);

        cn.cerrar_conexion(); // Cerramos conexión de lectura antes de la transacción

        // 5. Procesar el pago en base de datos
        if (!detalles.empty()) {
            std::cout << "\nProcesando cobro de Q" << total_venta << " y actualizando inventarios..." << std::endl;
            ejecutarVenta(id_cliente, id_empleado, serie, no_factura, detalles);
        }
        else {
            std::cout << "\n[Aviso] Venta cancelada: El carrito esta vacio." << std::endl;
        }
    }

    // ==== PROCESAMIENTO TRANSACCIONAL DE LA VENTA ====
    void ejecutarVenta(int id_c, int id_e, char serie, int no, std::vector<Carrito> det) {
        if (det.empty() || id_c <= 0 || id_e <= 0 || no <= 0) {
            std::cerr << "xx Error: Parametros transaccionales invalidos o Carrito vacio. xx" << std::endl;
            return;
        }

        ConexionBD cn;
        cn.abrir_conexion();
        MYSQL* conn = cn.getConector();

        if (conn) {
            // 1. Verificación de última hora del Stock (Seguridad Concurrente)
            for (auto const& item : det) {
                int stock_actual = obtenerExistencia(conn, item.id_producto);
                if (stock_actual < item.cantidad) {
                    std::cerr << "\nxx Venta cancelada de forma automatica: Stock insuficiente en servidor para el ID: "
                        << item.id_producto << " (" << item.nombre_producto << ") xx" << std::endl;
                    cn.cerrar_conexion();
                    return;
                }
            }

            // 2. Iniciamos bloque transaccional ACID
            mysql_query(conn, "START TRANSACTION");

            // 3. Insertar el maestro de la venta (La Factura)
            std::string q_venta = "INSERT INTO ventas(no_factura, serie, fecha_factura, id_cliente, id_empleado, fecha_ingreso) VALUES (?, ?, NOW(), ?, ?, NOW())";
            MYSQL_STMT* stmt_venta = mysql_stmt_init(conn);

            if (!stmt_venta || mysql_stmt_prepare(stmt_venta, q_venta.c_str(), q_venta.length()) != 0) {
                if (stmt_venta) mysql_stmt_close(stmt_venta);
                mysql_query(conn, "ROLLBACK");
                cn.cerrar_conexion();
                return;
            }

            MYSQL_BIND bind_v[4];
            std::memset(bind_v, 0, sizeof(bind_v));
            std::string serie_str(1, serie);

            bind_v[0].buffer_type = MYSQL_TYPE_LONG;   bind_v[0].buffer = &no;
            bind_v[1].buffer_type = MYSQL_TYPE_STRING; bind_v[1].buffer = (char*)serie_str.c_str(); bind_v[1].buffer_length = 1;
            bind_v[2].buffer_type = MYSQL_TYPE_LONG;   bind_v[2].buffer = &id_c;
            bind_v[3].buffer_type = MYSQL_TYPE_LONG;   bind_v[3].buffer = &id_e;

            mysql_stmt_bind_param(stmt_venta, bind_v);
            if (mysql_stmt_execute(stmt_venta) != 0) {
                mysql_stmt_close(stmt_venta);
                mysql_query(conn, "ROLLBACK");
                cn.cerrar_conexion();
                return;
            }

            // Recuperamos el ID autogenerado de la factura para enlazar los detalles
            int id_v = (int)mysql_insert_id(conn);
            mysql_stmt_close(stmt_venta);

            // 4. Preparar statements para el Detalle y el Descuento de Stock
            std::string q_detalle = "INSERT INTO ventas_detalle(id_venta, id_producto, cantidad, precio_unitario) VALUES (?, ?, ?, ?)";
            std::string q_stock = "UPDATE productos SET existencia = existencia - ? WHERE id_producto = ?";

            MYSQL_STMT* stmt_det = mysql_stmt_init(conn);
            MYSQL_STMT* stmt_stk = mysql_stmt_init(conn);

            if (!stmt_det || !stmt_stk ||
                mysql_stmt_prepare(stmt_det, q_detalle.c_str(), q_detalle.length()) != 0 ||
                mysql_stmt_prepare(stmt_stk, q_stock.c_str(), q_stock.length()) != 0) {

                if (stmt_det) mysql_stmt_close(stmt_det);
                if (stmt_stk) mysql_stmt_close(stmt_stk);
                mysql_query(conn, "ROLLBACK");
                cn.cerrar_conexion();
                return;
            }

            // 5. Procesar el lote de productos
            bool error = false;
            for (auto const& i : det) {
                MYSQL_BIND bind_d[4];
                std::memset(bind_d, 0, sizeof(bind_d));
                double precio = i.precio_unitario;
                int cant = i.cantidad;
                int prod_id = i.id_producto;

                bind_d[0].buffer_type = MYSQL_TYPE_LONG;   bind_d[0].buffer = &id_v;
                bind_d[1].buffer_type = MYSQL_TYPE_LONG;   bind_d[1].buffer = &prod_id;
                bind_d[2].buffer_type = MYSQL_TYPE_LONG;   bind_d[2].buffer = &cant;
                bind_d[3].buffer_type = MYSQL_TYPE_DOUBLE; bind_d[3].buffer = &precio; // Cambiado a DOUBLE

                mysql_stmt_bind_param(stmt_det, bind_d);
                if (mysql_stmt_execute(stmt_det) != 0) { error = true; break; }

                MYSQL_BIND bind_s[2];
                std::memset(bind_s, 0, sizeof(bind_s));
                bind_s[0].buffer_type = MYSQL_TYPE_LONG;   bind_s[0].buffer = &cant;
                bind_s[1].buffer_type = MYSQL_TYPE_LONG;   bind_s[1].buffer = &prod_id;

                mysql_stmt_bind_param(stmt_stk, bind_s);
                if (mysql_stmt_execute(stmt_stk) != 0) { error = true; break; }
            }

            mysql_stmt_close(stmt_det);
            mysql_stmt_close(stmt_stk);

            // 6. Cierre de la operación (Consolidación o Aborto)
            if (!error) {
                mysql_query(conn, "COMMIT");
                std::cout << ">> [EXITO] Venta registrada y stock descontado correctamente." << std::endl;
                std::cout << "==========================================================" << std::endl;
            }
            else {
                mysql_query(conn, "ROLLBACK");
                std::cerr << "xx [ERROR CRITICO] Fallo el procesamiento del detalle. Rollback aplicado. xx" << std::endl;
            }
        }
        cn.cerrar_conexion();
    }
};
package org.nativelisp.studio;

import java.util.concurrent.CopyOnWriteArrayList;

final class ChatEvents {
    interface Observer { void accept(String event, String value); }
    private final CopyOnWriteArrayList<Observer> observers = new CopyOnWriteArrayList<>();
    void subscribe(Observer observer) { observers.addIfAbsent(observer); }
    void unsubscribe(Observer observer) { observers.remove(observer); }
    void publish(String event, String value) {
        for (Observer observer : observers) observer.accept(event, value);
    }
}
